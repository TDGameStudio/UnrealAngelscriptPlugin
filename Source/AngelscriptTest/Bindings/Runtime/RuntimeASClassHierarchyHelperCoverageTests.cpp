#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "Components/ActorTestSpawner.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ASClassHierarchyHelperCoveragePrivate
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

    struct FCurrentASClassHierarchyRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentASClassHierarchyRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ASClassHierarchySeed"),TEXT("ASClassHierarchySeed.as"),TEXT("int ASClassHierarchySeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    namespace AngelscriptFunctionalTestUtils
    {
        static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentASClassHierarchyRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
        {
            const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
            if(!Test.TestEqual(TEXT("Original hierarchy module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
                ||!Test.TestTrue(TEXT("Original hierarchy source stays under current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
                ||!Test.TestTrue(TEXT("Original hierarchy source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
            if(!Test.TestTrue(TEXT("Current Runtime structurally publishes original hierarchy module"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied))return nullptr;
            return Fixture.Runtime.CompiledOwner->FindScriptClass(ClassName.ToString());
        }
	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}
    }
TEST_CLASS_WITH_FLAGS(ASClassHierarchyHelperCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static UBlueprint* CreateTransientBlueprintChild(
		FAutomationTestBase& Test,
		UClass* ParentClass,
		FStringView Suffix,
		const TCHAR* CallingContext = TEXT("AngelscriptASClassHelperTests"))
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(ParentClass, TEXT("ASClass helper test case should receive a valid script parent class")))
		{
			return nullptr;
		}

		const FString PackagePath = FString::Printf(
			TEXT("/Temp/AngelscriptASClassHelper_%.*s_%s"),
			Suffix.Len(),
			Suffix.GetData(),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		UPackage* BlueprintPackage = CreatePackage(*PackagePath);
		if (!LocalAssert.IsNotNull(BlueprintPackage, TEXT("ASClass helper test case should create a transient blueprint package")))
		{
			return nullptr;
		}

		BlueprintPackage->SetFlags(RF_Transient);
		const FName BlueprintName(*FPackageName::GetLongPackageAssetName(PackagePath));

		UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(
			ParentClass,
			BlueprintPackage,
			BlueprintName,
			BPTYPE_Normal,
			UBlueprint::StaticClass(),
			UBlueprintGeneratedClass::StaticClass(),
			CallingContext);
		if (!LocalAssert.IsNotNull(Blueprint, TEXT("ASClass helper test case should create a transient blueprint asset")))
		{
			return nullptr;
		}

		return Blueprint;
	}

	static bool CompileAndValidateBlueprint(FAutomationTestBase& Test, UBlueprint& Blueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(&Blueprint);
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsNotNull(Blueprint.GeneratedClass.Get(), TEXT("ASClass helper test case should compile the transient blueprint"));
	}

	static void CleanupBlueprint(UBlueprint*& Blueprint)
	{
		if (Blueprint == nullptr)
		{
			return;
		}

		if (UClass* BlueprintClass = Blueprint->GeneratedClass)
		{
			BlueprintClass->MarkAsGarbage();
		}

		if (UPackage* BlueprintPackage = Blueprint->GetOutermost())
		{
			BlueprintPackage->MarkAsGarbage();
		}

		Blueprint->MarkAsGarbage();
		CollectGarbage(RF_NoFlags, true);
		Blueprint = nullptr;
	}

	struct FScopedTransientBlueprint
	{
		UBlueprint* BlueprintAsset = nullptr;

		~FScopedTransientBlueprint()
		{
			CleanupBlueprint(BlueprintAsset);
		}

		UClass* GetGeneratedClass() const
		{
			return BlueprintAsset != nullptr ? BlueprintAsset->GeneratedClass.Get() : nullptr;
		}
	};

public:
	TEST_METHOD(HierarchyHelpersResolveScriptAndNativeAncestors)
	{
        FCurrentASClassHierarchyRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("ASClass hierarchy fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);
		static const FName ModuleName(TEXT("TestASClassHierarchyHelpers"));


		UClass* ScriptParentClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("TestASClassHierarchyHelpers.as"),
			NormalizeInlineASSource(TEXT(R"AS(
				UCLASS()
				class AScriptHierarchyHelperParent : AActor
				{
					UPROPERTY()
					int Marker = 17;
				}
				)AS")),
			TEXT("AScriptHierarchyHelperParent"));
		if (ScriptParentClass == nullptr)
		{
			return;
		}

		UASClass* ScriptASClass = Cast<UASClass>(ScriptParentClass);
		ASSERT_THAT(IsNotNull(ScriptASClass, TEXT("ASClass helper test case should compile the script parent as a UASClass")));

		ASClassHierarchyHelperCoverage::FScopedTransientBlueprint Blueprint;
		Blueprint.BlueprintAsset = ASClassHierarchyHelperCoverage::CreateTransientBlueprintChild(*TestRunner, ScriptParentClass, TEXT("HierarchyHelpers"));
		if (Blueprint.BlueprintAsset == nullptr)
		{
			return;
		}

		if (!ASClassHierarchyHelperCoverage::CompileAndValidateBlueprint(*TestRunner, *Blueprint.BlueprintAsset))
		{
			return;
		}

		UClass* BlueprintChildClass = Blueprint.GetGeneratedClass();
		ASSERT_THAT(IsNotNull(BlueprintChildClass, TEXT("ASClass helper test case should produce a generated Blueprint child class")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* BlueprintChildActor = AngelscriptFunctionalTestUtils::SpawnScriptActor(*TestRunner, Spawner, BlueprintChildClass);
		ASSERT_THAT(IsNotNull(BlueprintChildActor, TEXT("ASClass helper test case should spawn the Blueprint child actor")));

		UASClass* ScriptAncestorFromScriptClass = UASClass::GetFirstASClass(ScriptParentClass);
		UASClass* ScriptAncestorFromBlueprintClass = UASClass::GetFirstASClass(BlueprintChildClass);
		UASClass* ScriptAncestorFromBlueprintActor = UASClass::GetFirstASClass(BlueprintChildActor);
		UClass* ScriptOrNativeFromBlueprintClass = UASClass::GetFirstASOrNativeClass(BlueprintChildClass);
		UClass* ScriptOrNativeFromNativeActor = UASClass::GetFirstASOrNativeClass(AActor::StaticClass());

		ASSERT_THAT(IsTrue(ScriptAncestorFromScriptClass == ScriptParentClass, TEXT("ASClass helper test case should resolve the script parent from the script class itself")));
		ASSERT_THAT(IsTrue(ScriptAncestorFromBlueprintClass == ScriptParentClass, TEXT("ASClass helper test case should resolve the script parent from the Blueprint child class")));
		ASSERT_THAT(IsTrue(ScriptAncestorFromBlueprintActor == ScriptParentClass, TEXT("ASClass helper test case should resolve the script parent from the Blueprint child actor instance")));
		ASSERT_THAT(IsTrue(ScriptOrNativeFromBlueprintClass == ScriptParentClass, TEXT("ASClass helper test case should prefer the script ancestor over the generated Blueprint class")));
		ASSERT_THAT(IsTrue(ScriptOrNativeFromNativeActor == AActor::StaticClass(), TEXT("ASClass helper test case should return AActor for native AActor fallback")));
	}
};
}
#endif
