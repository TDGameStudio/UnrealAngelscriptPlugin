#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "Containers/Set.h"
#include "Misc/ScopeExit.h"
#include "UObject/CoreNet.h"
#include "UObject/FieldIterator.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ASClassReplicationCoveragePrivate
{
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}

    struct FCurrentASClassReplicationRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentASClassReplicationRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ASClassReplicationSeed"),TEXT("ASClassReplicationSeed.as"),TEXT("int ASClassReplicationSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentASClassReplicationRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
    {
        const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
        if(!Test.TestEqual(TEXT("Original replication module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
            ||!Test.TestTrue(TEXT("Replication source stays inside its Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original replication source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
        if(!Test.TestTrue(TEXT("Current Runtime publishes original parent/child replication module"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied))return nullptr;
        return Fixture.Runtime.CompiledOwner->FindScriptClass(ClassName.ToString());
    }
TEST_CLASS_WITH_FLAGS(ASClassReplicationCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName ModuleName = FName(TEXT("ASClassLifetimeScriptReplicationList"));
	inline static const FString ScriptFilename = FString(TEXT("ASClassLifetimeScriptReplicationList.as"));
	inline static const FName ParentClassName = FName(TEXT("AReplicationParent"));
	inline static const FName ChildClassName = FName(TEXT("AReplicationChild"));
	inline static const FName ParentValueName = FName(TEXT("ParentValue"));
	inline static const FName ChildValueName = FName(TEXT("ChildValue"));
	inline static const FName ChildNotifiedValueName = FName(TEXT("ChildNotifiedValue"));
	inline static const FName ChildRepNotifyFunctionName = FName(TEXT("OnRep_ChildNotifiedValue"));

	static FName ResolveReplicatedPropertyName(const UClass* OwnerClass, const FLifetimeProperty& LifetimeProperty)
	{
		for (TFieldIterator<FProperty> It(OwnerClass); It; ++It)
		{
			if (It->RepIndex == LifetimeProperty.RepIndex)
			{
				return It->GetFName();
			}
		}

		return NAME_None;
	}

	static TArray<FName> CollectReplicatedPropertyNamesFromLifetimeProps(
		const UClass* OwnerClass,
		const TArray<FLifetimeProperty>& LifetimeProperties)
	{
		TArray<FName> PropertyNames;
		PropertyNames.Reserve(LifetimeProperties.Num());

		for (const FLifetimeProperty& LifetimeProperty : LifetimeProperties)
		{
			const FName PropertyName = ResolveReplicatedPropertyName(OwnerClass, LifetimeProperty);
			if (PropertyName != NAME_None)
			{
				PropertyNames.Add(PropertyName);
			}
		}

		return PropertyNames;
	}

public:
	TEST_METHOD(LifetimeScriptReplicationListIncludesInheritedReplicatedProperties)
	{
        FCurrentASClassReplicationRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("ASClass replication fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AReplicationParent : AActor
			{
				AReplicationParent()
				{
					SetReplicates(true);
				}

				UPROPERTY(Replicated)
				int ParentValue = 7;
			}

			UCLASS()
			class AReplicationChild : AReplicationParent
			{
				UPROPERTY(Replicated)
				int ChildValue = 11;

				UPROPERTY(ReplicatedUsing=OnRep_ChildNotifiedValue)
				int ChildNotifiedValue = 29;

				UFUNCTION()
				void OnRep_ChildNotifiedValue()
				{
				}
			}
			)AS"));

		UClass* ParentClass = CompileScriptModule(
			*TestRunner,
			Runtime,
			ASClassReplicationCoverage::ModuleName,
			ASClassReplicationCoverage::ScriptFilename,
			ScriptSource,
			ASClassReplicationCoverage::ParentClassName);
		if (ParentClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = Runtime.Runtime.CompiledOwner->FindScriptClass(ASClassReplicationCoverage::ChildClassName.ToString());
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("ASClass replication test case should generate the child script class")));
		if (ChildClass == nullptr)
		{
			return;
		}

		UASClass* ChildASClass = Cast<UASClass>(ChildClass);
		ASSERT_THAT(IsNotNull(ChildASClass, TEXT("ASClass replication test case should compile the child as a UASClass")));
		if (ChildASClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ParentClass, ChildClass->GetSuperClass(), TEXT("ASClass replication test case should keep the child superclass exact")));

		FProperty* ParentValueProperty = FindFProperty<FProperty>(ChildClass, ASClassReplicationCoverage::ParentValueName);
		FProperty* ChildValueProperty = FindFProperty<FProperty>(ChildClass, ASClassReplicationCoverage::ChildValueName);
		FProperty* ChildNotifiedValueProperty = FindFProperty<FProperty>(ChildClass, ASClassReplicationCoverage::ChildNotifiedValueName);
		ASSERT_THAT(IsNotNull(ParentValueProperty, TEXT("ASClass replication test case should expose the inherited ParentValue property")));
		ASSERT_THAT(IsNotNull(ChildValueProperty, TEXT("ASClass replication test case should expose the child ChildValue property")));
		ASSERT_THAT(IsNotNull(ChildNotifiedValueProperty, TEXT("ASClass replication test case should expose the child ChildNotifiedValue property")));
		if (ParentValueProperty == nullptr || ChildValueProperty == nullptr || ChildNotifiedValueProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ParentValueProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ASClass replication test case should mark ParentValue as replicated")));
		ASSERT_THAT(IsTrue(ChildValueProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ASClass replication test case should mark ChildValue as replicated")));
		ASSERT_THAT(IsTrue(ChildNotifiedValueProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ASClass replication test case should mark ChildNotifiedValue as replicated")));
		ASSERT_THAT(IsTrue(ChildNotifiedValueProperty->HasAnyPropertyFlags(CPF_RepNotify), TEXT("ASClass replication test case should mark ChildNotifiedValue as a RepNotify property")));
		ASSERT_THAT(AreEqual(
			ASClassReplicationCoverage::ChildRepNotifyFunctionName,
			ChildNotifiedValueProperty->RepNotifyFunc,
			TEXT("ASClass replication test case should preserve the RepNotify function name on the generated child property")));

		TArray<FLifetimeProperty> LifetimeProperties;
		ChildASClass->GetLifetimeScriptReplicationList(LifetimeProperties);

		const TArray<FName> ReplicatedPropertyNames =
			ASClassReplicationCoverage::CollectReplicatedPropertyNamesFromLifetimeProps(ChildClass, LifetimeProperties);

		TSet<FName> UniquePropertyNames;
		for (const FName PropertyName : ReplicatedPropertyNames)
		{
			UniquePropertyNames.Add(PropertyName);
		}

		ASSERT_THAT(AreEqual(
			3,
			LifetimeProperties.Num(),
			TEXT("ASClass replication test case should collect exactly the script replicated properties declared across the parent-child chain")));
		ASSERT_THAT(AreEqual(
			LifetimeProperties.Num(),
			ReplicatedPropertyNames.Num(),
			TEXT("ASClass replication test case should resolve every lifetime replication entry back to a concrete property name")));
		ASSERT_THAT(AreEqual(
			ReplicatedPropertyNames.Num(),
			UniquePropertyNames.Num(),
			TEXT("ASClass replication test case should not duplicate inherited script replicated properties in the lifetime list")));
		ASSERT_THAT(IsTrue(
			ReplicatedPropertyNames.Contains(ASClassReplicationCoverage::ParentValueName),
			TEXT("ASClass replication test case should include the parent replicated property in the child lifetime list")));
		ASSERT_THAT(IsTrue(
			ReplicatedPropertyNames.Contains(ASClassReplicationCoverage::ChildValueName),
			TEXT("ASClass replication test case should include the direct child replicated property in the child lifetime list")));
		ASSERT_THAT(IsTrue(
			ReplicatedPropertyNames.Contains(ASClassReplicationCoverage::ChildNotifiedValueName),
			TEXT("ASClass replication test case should include the child RepNotify property in the child lifetime list")));
	}
};
}
#endif
