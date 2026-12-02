#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ObjectConstructionCoveragePrivate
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

    struct FCurrentObjectConstructionRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentObjectConstructionRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ObjectConstructionSeed"),TEXT("ObjectConstructionSeed.as"),TEXT("int ObjectConstructionSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    namespace AngelscriptFunctionalTestUtils
    {
        static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentObjectConstructionRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
        {
            const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
            if(!Test.TestEqual(TEXT("Original object module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
                ||!Test.TestTrue(TEXT("Original object source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
                ||!Test.TestTrue(TEXT("Complete original object source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
            if(!Test.TestTrue(TEXT("Current Runtime publishes the original UObject carrier"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied))return nullptr;
            UClass* Result=Fixture.Runtime.CompiledOwner->FindScriptClass(ClassName.ToString());
            Test.TestNotNull(TEXT("Original UE coverage carrier class is published"),Result);
            return Result;
        }
	template <typename PropertyType, typename ValueType>
	inline bool ReadPropertyValue(
		FAutomationTestBase& Test,
		UObject* Object,
		FName PropertyName,
		ValueType& OutValue)
	{
		if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object))
		{
			return false;
		}

		PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), PropertyName);
		if (!Test.TestNotNull(
			*FString::Printf(TEXT("Test property '%s' should exist"), *PropertyName.ToString()),
			Property))
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(Object);
		return true;
	}
    }
TEST_CLASS_WITH_FLAGS(ObjectConstructionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName ModuleName = FName(TEXT("ASClassObjectConstruction"));
	inline static const FString ScriptFilename = FString(TEXT("ASClassObjectConstruction.as"));
	inline static const FName GeneratedClassName = FName(TEXT("UObjectConstructionCarrier"));
	inline static const FName CtorCountPropertyName = FName(TEXT("CtorCount"));
	inline static const FName DefaultValuePropertyName = FName(TEXT("DefaultValue"));
	inline static const FName DefaultLabelPropertyName = FName(TEXT("DefaultLabel"));
	inline static const FString ExpectedDefaultLabel = FString(TEXT("ObjectDefaults"));
	static constexpr int32 ExpectedCtorCount = 1;
	static constexpr int32 ExpectedDefaultValue = 7;
	struct FObjectConstructionSnapshot
	{
		int32 CtorCount = INDEX_NONE;
		int32 DefaultValue = INDEX_NONE;
		FString DefaultLabel;
	};

	static UASClass* CompileObjectConstructionCarrier(
		FAutomationTestBase& Test,
		FCurrentObjectConstructionRuntime& Runtime)
	{
		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UObjectConstructionCarrier : UObject
			{
				UPROPERTY()
				int CtorCount = 0;

				UPROPERTY()
				int DefaultValue = 0;

				UPROPERTY()
				FString DefaultLabel;

				UObjectConstructionCarrier()
				{
					CtorCount += 1;
				}

				default DefaultValue = 7;
				default DefaultLabel = "ObjectDefaults";
			}
			)AS"));

		UClass* GeneratedClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			Test,
			Runtime,
			ModuleName,
			ScriptFilename,
			ScriptSource,
			GeneratedClassName);
		if (GeneratedClass == nullptr)
		{
			return nullptr;
		}

		UASClass* GeneratedASClass = Cast<UASClass>(GeneratedClass);
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(
				GeneratedASClass,
				TEXT("ASClass object-construction test case should compile the carrier into a UASClass")))
		{
			return nullptr;
		}

		bool bHasRequiredFunctions = true;
		bHasRequiredFunctions &= LocalAssert.IsNotNull(
			GeneratedASClass->ConstructFunction,
			TEXT("ASClass object-construction test case should bind the script constructor function"));
		bHasRequiredFunctions &= LocalAssert.IsNotNull(
			GeneratedASClass->DefaultsFunction,
			TEXT("ASClass object-construction test case should bind the defaults function"));
		bHasRequiredFunctions &= LocalAssert.IsNotNull(
			GeneratedASClass->ScriptTypePtr,
			TEXT("ASClass object-construction test case should keep a live script type pointer"));
		if (!bHasRequiredFunctions)
		{
			return nullptr;
		}

		return GeneratedASClass;
	}

	static bool ReadConstructionSnapshot(
		FAutomationTestBase& Test,
		UObject* Object,
		FObjectConstructionSnapshot& OutSnapshot)
	{
		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(Test, Object, CtorCountPropertyName, OutSnapshot.CtorCount))
		{
			return false;
		}

		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(Test, Object, DefaultValuePropertyName, OutSnapshot.DefaultValue))
		{
			return false;
		}

		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FStrProperty>(Test, Object, DefaultLabelPropertyName, OutSnapshot.DefaultLabel))
		{
			return false;
		}

		return true;
	}

	static bool VerifySnapshot(
		FAutomationTestBase& Test,
		const FString& ScopeLabel,
		const FObjectConstructionSnapshot& Snapshot,
		int32 ExpectedCtorCountForScope)
	{
		FNoDiscardAsserter LocalAssert(Test);
		const bool bCtorCountMatches = LocalAssert.AreEqual(
			ExpectedCtorCountForScope,
			Snapshot.CtorCount,
			*FString::Printf(TEXT("%s should observe the expected constructor count"), *ScopeLabel));
		const bool bDefaultValueMatches = LocalAssert.AreEqual(
			ExpectedDefaultValue,
			Snapshot.DefaultValue,
			*FString::Printf(TEXT("%s should preserve the scripted integer default"), *ScopeLabel));
		const bool bDefaultLabelMatches = LocalAssert.AreEqual(
			ExpectedDefaultLabel,
			Snapshot.DefaultLabel,
			*FString::Printf(TEXT("%s should preserve the scripted string default"), *ScopeLabel));

		return bCtorCountMatches && bDefaultValueMatches && bDefaultLabelMatches;
	}

	static void ReleaseObject(TWeakObjectPtr<UObject>& WeakObject)
	{
		if (!WeakObject.IsValid())
		{
			return;
		}

		WeakObject->RemoveFromRoot();
		WeakObject->MarkAsGarbage();
		WeakObject = nullptr;
	}

public:
	TEST_METHOD(StaticObjectConstructorAppliesScriptConstructorAndDefaultsOnce)
	{
        FCurrentObjectConstructionRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Object construction fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		ON_SCOPE_EXIT
		{
			Runtime.Runtime.CompiledOwner->Stop();
			CollectGarbage(RF_NoFlags, true);
		};

		UASClass* GeneratedASClass = ObjectConstructionCoverage::CompileObjectConstructionCarrier(*TestRunner, Runtime);
		if (GeneratedASClass == nullptr)
		{
			return;
		}

		UObject* DefaultObject = GeneratedASClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("ASClass object-construction test case should expose a generated class default object")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		ObjectConstructionCoverage::FObjectConstructionSnapshot DefaultSnapshot;
		if (!ObjectConstructionCoverage::ReadConstructionSnapshot(*TestRunner, DefaultObject, DefaultSnapshot))
		{
			return;
		}

		UObject* FirstInstance = NewObject<UObject>(GetTransientPackage(), GeneratedASClass, TEXT("ObjectConstructionCarrierA"));
		UObject* SecondInstance = NewObject<UObject>(GetTransientPackage(), GeneratedASClass, TEXT("ObjectConstructionCarrierB"));
		ASSERT_THAT(IsNotNull(FirstInstance, TEXT("ASClass object-construction test case should create the first generated UObject instance")));
		ASSERT_THAT(IsNotNull(SecondInstance, TEXT("ASClass object-construction test case should create the second generated UObject instance")));
		if (FirstInstance == nullptr || SecondInstance == nullptr)
		{
			return;
		}

		FirstInstance->AddToRoot();
		SecondInstance->AddToRoot();

		TWeakObjectPtr<UObject> WeakFirstInstance = FirstInstance;
		TWeakObjectPtr<UObject> WeakSecondInstance = SecondInstance;
		ON_SCOPE_EXIT
		{
			ObjectConstructionCoverage::ReleaseObject(WeakSecondInstance);
			ObjectConstructionCoverage::ReleaseObject(WeakFirstInstance);
		};

		ObjectConstructionCoverage::FObjectConstructionSnapshot FirstSnapshot;
		ObjectConstructionCoverage::FObjectConstructionSnapshot SecondSnapshot;
		if (!ObjectConstructionCoverage::ReadConstructionSnapshot(*TestRunner, FirstInstance, FirstSnapshot)
			|| !ObjectConstructionCoverage::ReadConstructionSnapshot(*TestRunner, SecondInstance, SecondSnapshot))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			GeneratedASClass->IsChildOf(UObject::StaticClass()),
			TEXT("ASClass object-construction test case should compile a plain UObject-generated class")));
		ASSERT_THAT(IsFalse(
			GeneratedASClass->IsChildOf(AActor::StaticClass()),
			TEXT("ASClass object-construction test case should keep the generated class out of the actor hierarchy")));
		ASSERT_THAT(IsTrue(
			FirstInstance != SecondInstance,
			TEXT("ASClass object-construction test case should create distinct runtime instances")));
		ASSERT_THAT(IsTrue(
			FirstInstance != DefaultObject && SecondInstance != DefaultObject,
			TEXT("ASClass object-construction test case should keep runtime instances distinct from the class default object")));

		ObjectConstructionCoverage::VerifySnapshot(
			*TestRunner,
			TEXT("ASClass object-construction test case class default object"),
			DefaultSnapshot,
			ObjectConstructionCoverage::ExpectedCtorCount);
		ObjectConstructionCoverage::VerifySnapshot(
			*TestRunner,
			TEXT("ASClass object-construction test case first instance"),
			FirstSnapshot,
			ObjectConstructionCoverage::ExpectedCtorCount);
		ObjectConstructionCoverage::VerifySnapshot(
			*TestRunner,
			TEXT("ASClass object-construction test case second instance"),
			SecondSnapshot,
			ObjectConstructionCoverage::ExpectedCtorCount);

		ASSERT_THAT(AreEqual(
			ObjectConstructionCoverage::ExpectedCtorCount,
			SecondSnapshot.CtorCount,
			TEXT("ASClass object-construction test case should keep the second instance constructor count isolated from the first instance")));
		ASSERT_THAT(AreEqual(
			FirstSnapshot.DefaultValue,
			SecondSnapshot.DefaultValue,
			TEXT("ASClass object-construction test case should keep both runtime instances on the same scripted integer default")));
		ASSERT_THAT(AreEqual(
			FirstSnapshot.DefaultLabel,
			SecondSnapshot.DefaultLabel,
			TEXT("ASClass object-construction test case should keep both runtime instances on the same scripted string default")));
	}
};
}
#endif
