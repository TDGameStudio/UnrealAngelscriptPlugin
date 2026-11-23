#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ASClassTickSettingsCoveragePrivate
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

    struct FCurrentASClassTickRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentASClassTickRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ASClassTickSeed"),TEXT("ASClassTickSeed.as"),TEXT("int ASClassTickSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    namespace AngelscriptFunctionalTestUtils
    {
        static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentASClassTickRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
        {
            const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
            if(!Test.TestEqual(TEXT("Original tick module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
                ||!Test.TestTrue(TEXT("Original tick source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
                ||!Test.TestTrue(TEXT("Complete original tick source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
            if(!Test.TestTrue(TEXT("Current Runtime publishes original parent/child tick classes"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied))return nullptr;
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
TEST_CLASS_WITH_FLAGS(ASClassTickSettingsCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
inline static const FName ASClassTickSettingsModuleName = FName(TEXT("ASClassTickSettings"));
inline static const FString ASClassTickSettingsFilename = FString(TEXT("ASClassTickSettings.as"));
inline static const FName ASClassTickParentName = FName(TEXT("AScriptTickParent"));
inline static const FName ASClassTickChildName = FName(TEXT("AScriptTickChild"));

public:
	TEST_METHOD(TickSettingsEnableChildTickWhenReceiveTickIsImplemented)
	{
        FCurrentASClassTickRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Tick settings fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);


		// UE 5.7: AActor::ReceiveTick is no longer a BlueprintImplementableEvent.
		// Use Tick (the AngelScript-idiomatic name) instead.
		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AScriptTickParent : AActor
			{
			}

			UCLASS()
			class AScriptTickChild : AScriptTickParent
			{
				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
				}
			}
			)AS"));

		UClass* ChildClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			*TestRunner, Runtime, ASClassTickSettingsModuleName, ASClassTickSettingsFilename, ScriptSource, ASClassTickChildName);
		if (ChildClass == nullptr) { return; }

		UASClass* ParentASClass = Cast<UASClass>(Runtime.Runtime.CompiledOwner->FindScriptClass(ASClassTickParentName.ToString()));
		UASClass* ChildASClass = Cast<UASClass>(ChildClass);
		ASSERT_THAT(IsNotNull(ParentASClass, TEXT("ASClass tick-settings test should resolve the generated parent UASClass")));
		ASSERT_THAT(IsNotNull(ChildASClass, TEXT("ASClass tick-settings test should compile the child actor as a UASClass")));

		ASSERT_THAT(IsFalse(ParentASClass->bCanEverTick, TEXT("ASClass tick-settings test should keep the parent class out of tick when it declares no tick overrides")));
		ASSERT_THAT(IsTrue(ChildASClass->bCanEverTick, TEXT("ASClass tick-settings test should enable tick on the child class when Tick is implemented")));
		ASSERT_THAT(IsTrue(ChildASClass->bStartWithTickEnabled, TEXT("ASClass tick-settings test should start the child class with tick enabled when Tick is implemented")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* SpawnedChild = AngelscriptFunctionalTestUtils::SpawnScriptActor(*TestRunner, Spawner, ChildClass);
		ASSERT_THAT(IsNotNull(SpawnedChild, TEXT("ASClass tick-settings test should spawn a child actor instance")));

		ASSERT_THAT(IsTrue(SpawnedChild->PrimaryActorTick.bCanEverTick, TEXT("ASClass tick-settings test should propagate bCanEverTick onto a spawned child actor")));
		ASSERT_THAT(IsTrue(SpawnedChild->PrimaryActorTick.bStartWithTickEnabled, TEXT("ASClass tick-settings test should propagate bStartWithTickEnabled onto a spawned child actor")));
	}
};
}
#endif
