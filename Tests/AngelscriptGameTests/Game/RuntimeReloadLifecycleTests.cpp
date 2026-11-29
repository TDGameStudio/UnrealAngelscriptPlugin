#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
#define ASTEST_AS(Source) AngelscriptRuntimeReloadLifecycleTests::NormalizeInlineASSource(TEXT(Source))
namespace AngelscriptRuntimeReloadLifecycleTests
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

    struct FRuntimeReloadLifecycleFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/reload-actor-lifecycle") / Id);
        FAngelscriptRuntime Runtime;
        bool Write(const FString& Filename, const FString& Source)
        {
            return IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(Source, *(Root / Filename));
        }
        bool Start()
        {
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASReloadLifecycle_") + Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
        FAngelscriptEngine* Context() const
        {
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
        }
        bool DiscardModule(const TCHAR* Name)
        {
            if (!Context()) return false;
            FAngelscriptEngineScope Scope(*Context());
            return Context()->DiscardModule(Name);
        }
    };
}
using namespace AngelscriptRuntimeReloadLifecycleTests;

struct FBindFixture_RuntimeReloadLifecycleTests_ReloadLifecycle_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ReloadLifecycle = FBindFixture_RuntimeReloadLifecycleTests_ReloadLifecycle_0;

private:
    // These adapters preserve the retained scenario's calls and assertions while
    // replacing its dormant engine factory with the same new disk Runtime API.
    static UClass* FindGeneratedClass(FRuntimeReloadLifecycleFixture* Fixture, FName Name)
    {
        return Fixture->Runtime.FindScriptClass(Name.ToString());
    }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    {
        return Class ? Class->FindFunctionByName(Name) : nullptr;
    }
    static bool ExecuteGeneratedIntEventOnGameThread(UObject* Object, UFunction* Function, int32& OutResult)
    {
        if (!IsInGameThread() || !Object || !Function) return false;
        Object->ProcessEvent(Function, &OutResult);
        return true;
    }
    static bool CompileModuleWithResult(FRuntimeReloadLifecycleFixture* Fixture, ECompileType Type, FName Name,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::SoftReloadOnly || FPaths::GetBaseFilename(Filename) != Name.ToString()
            || !Fixture->Write(Filename, Source)) return false;
        const EAngelscriptSourceReloadResult Reload = Fixture->Runtime.ReloadSources();
        if (Reload == EAngelscriptSourceReloadResult::Applied) Result = ECompileResult::FullyHandled;
        return Result == ECompileResult::FullyHandled;
    }
    struct AngelscriptFunctionalTestUtils
    {
        static UClass* CompileScriptModule(FAutomationTestBase& Test, FRuntimeReloadLifecycleFixture& Fixture,
            FName ModuleName, const FString& Filename, const FString& Source, FName ClassName)
        {
            const bool bStarted = FPaths::GetBaseFilename(Filename) == ModuleName.ToString()
                && Fixture.Write(Filename, Source) && Fixture.Start();
            if (!bStarted) Test.AddInfo(TEXT("Runtime startup diagnostic: ") + Fixture.Runtime.GetDiagnostic());
            if (!Test.TestTrue(*FString::Printf(TEXT("Test module '%s' should compile"), *ModuleName.ToString()), bStarted)) return nullptr;
            UClass* Class = FindGeneratedClass(&Fixture, ClassName);
            Test.TestNotNull(*FString::Printf(TEXT("Test class '%s' should be generated"), *ClassName.ToString()), Class);
            return Class;
        }
        static AActor* SpawnScriptActor(FAutomationTestBase& Test, FActorTestSpawner& Spawner, UClass* Class)
        {
            if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), Class)) return nullptr;
            return &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        }
        static void BeginPlayActor(FRuntimeReloadLifecycleFixture& Fixture, AActor& Actor)
        {
            FAngelscriptEngine* Context = Fixture.Context();
            check(Context);
            FAngelscriptEngineScope Scope(*Context, &Actor);
            if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
        }
        template<typename PropertyType, typename ValueType>
        static bool ReadPropertyValue(FAutomationTestBase& Test, UObject* Object, FName PropertyName, ValueType& OutValue)
        {
            if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object)) return false;
            PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), PropertyName);
            if (!Test.TestNotNull(*FString::Printf(TEXT("Test property '%s' should exist"), *PropertyName.ToString()), Property)) return false;
            OutValue = Property->GetPropertyValue_InContainer(Object);
            return true;
        }
    };
	inline static const FName LifecycleModuleName = FName(TEXT("HotReloadLifecycle"));
	inline static const FString LifecycleFilename = FString(TEXT("HotReloadLifecycle.as"));
	inline static const FName LifecycleClassName = FName(TEXT("AHotReloadLifecycleTarget"));

	static void InitializeLifecycleSpawner(FActorTestSpawner& Spawner)
	{
		Spawner.InitializeGameSubsystems();
	}

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool ExecuteGetValue(
		FAutomationTestBase& Test,
		AActor* Actor,
		UFunction* Function,
		const int32 ExpectedValue,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(Actor, *FString::Printf(TEXT("%s should have a live actor"), Context)))
		{
			return false;
		}

		if (!LocalAssert.IsNotNull(Function, *FString::Printf(TEXT("%s should expose GetValue"), Context)))
		{
			return false;
		}

		int32 Result = 0;
		if (!LocalAssert.IsTrue(
				ExecuteGeneratedIntEventOnGameThread(Actor, Function, Result),
				*FString::Printf(TEXT("%s should execute GetValue"), Context)))
		{
			return false;
		}

		return LocalAssert.AreEqual(
			ExpectedValue,
			Result,
			*FString::Printf(TEXT("%s should surface the expected GetValue result"), Context));
	}

public:
	void DoesNotReplayBeginPlayOnLiveActor()
	{
		FRuntimeReloadLifecycleFixture Engine;
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*LifecycleModuleName.ToString());
		};

		const FString ScriptV1 = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadLifecycleTarget : AActor
			{
				UPROPERTY()
				int BeginPlayCount = 0;

				UPROPERTY()
				int PersistentCounter = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCount += 1;
					Log(n"HotReloadLifecycleTests", "V1 BeginPlay Count=" + BeginPlayCount + " PersistentCounter=" + PersistentCounter);
				}

				UFUNCTION()
				int GetValue()
				{
					Log(n"HotReloadLifecycleTests", "V1 GetValue PersistentCounter=" + PersistentCounter);
					return PersistentCounter;
				}
			}
			)AS");

		const FString ScriptV2 = ASTEST_AS(R"AS(
			UCLASS()
			class AHotReloadLifecycleTarget : AActor
			{
				UPROPERTY()
				int BeginPlayCount = 0;

				UPROPERTY()
				int PersistentCounter = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCount += 1;
					Log(n"HotReloadLifecycleTests", "V2 BeginPlay Count=" + BeginPlayCount + " PersistentCounter=" + PersistentCounter);
				}

				UFUNCTION()
				int GetValue()
				{
					int Result = PersistentCounter + 1;
					Log(n"HotReloadLifecycleTests", "V2 GetValue PersistentCounter=" + PersistentCounter + " Result=" + Result);
					return Result;
				}
			}
			)AS");

		UClass* InitialClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			*TestRunner,
			Engine,
			LifecycleModuleName,
			LifecycleFilename,
			ScriptV1,
			LifecycleClassName);
		ASSERT_THAT(IsNotNull(InitialClass, TEXT("Soft reload lifecycle test case should compile the initial script class")));

		FIntProperty* BeginPlayCountProperty = FindFProperty<FIntProperty>(InitialClass, TEXT("BeginPlayCount"));
		FIntProperty* PersistentCounterProperty = FindFProperty<FIntProperty>(InitialClass, TEXT("PersistentCounter"));
		UFunction* GetValueBeforeReload = FindGeneratedFunction(InitialClass, TEXT("GetValue"));
		ASSERT_THAT(IsNotNull(BeginPlayCountProperty, TEXT("Soft reload lifecycle test case should expose BeginPlayCount before reload")));
		ASSERT_THAT(IsNotNull(PersistentCounterProperty, TEXT("Soft reload lifecycle test case should expose PersistentCounter before reload")));
		ASSERT_THAT(IsNotNull(GetValueBeforeReload, TEXT("Soft reload lifecycle test case should expose GetValue before reload")));

		FActorTestSpawner Spawner;
		InitializeLifecycleSpawner(Spawner);

		AActor* ExistingActor = AngelscriptFunctionalTestUtils::SpawnScriptActor(*TestRunner, Spawner, InitialClass);
		ASSERT_THAT(IsNotNull(ExistingActor, TEXT("Soft reload lifecycle test case should spawn the script actor")));

		AngelscriptFunctionalTestUtils::BeginPlayActor(Engine, *ExistingActor);

		int32 BeginPlayCountBeforeReload = 0;
		ASSERT_THAT(IsTrue(
			AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, ExistingActor, TEXT("BeginPlayCount"), BeginPlayCountBeforeReload),
			TEXT("Soft reload lifecycle test case should read BeginPlayCount before reload")));

		ASSERT_THAT(AreEqual(
			1,
			BeginPlayCountBeforeReload,
			TEXT("Soft reload lifecycle test case should invoke BeginPlay exactly once before reload")));

		PersistentCounterProperty->SetPropertyValue_InContainer(ExistingActor, 41);
		ASSERT_THAT(IsTrue(ExecuteGetValue(
			*TestRunner,
			ExistingActor,
			GetValueBeforeReload,
			41,
			TEXT("Soft reload lifecycle test case before reload"))));

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, LifecycleModuleName, LifecycleFilename, ScriptV2, ReloadResult),
			TEXT("Soft reload lifecycle test case should compile the body-only update on the soft reload path")));

		ASSERT_THAT(IsTrue(
			IsHandledReloadResult(ReloadResult),
			TEXT("Soft reload lifecycle test case should remain on a handled soft reload path")));

		UClass* ReloadedClass = FindGeneratedClass(&Engine, LifecycleClassName);
		ASSERT_THAT(IsNotNull(ReloadedClass, TEXT("Soft reload lifecycle test case should still expose the generated class after reload")));
		ASSERT_THAT(AreEqual(InitialClass, ReloadedClass, TEXT("Soft reload lifecycle test case should preserve the live UClass object")));
		ASSERT_THAT(AreEqual(ReloadedClass, ExistingActor->GetClass(), TEXT("Soft reload lifecycle test case should keep the live actor on the preserved class")));
		ASSERT_THAT(IsTrue(ExistingActor->HasActorBegunPlay(), TEXT("Soft reload lifecycle test case should keep the actor in begun-play state")));

		FIntProperty* ReloadedBeginPlayCountProperty = FindFProperty<FIntProperty>(ReloadedClass, TEXT("BeginPlayCount"));
		FIntProperty* ReloadedPersistentCounterProperty = FindFProperty<FIntProperty>(ReloadedClass, TEXT("PersistentCounter"));
		UFunction* GetValueAfterReload = FindGeneratedFunction(ReloadedClass, TEXT("GetValue"));
		ASSERT_THAT(IsNotNull(ReloadedBeginPlayCountProperty, TEXT("Soft reload lifecycle test case should still expose BeginPlayCount after reload")));
		ASSERT_THAT(IsNotNull(ReloadedPersistentCounterProperty, TEXT("Soft reload lifecycle test case should still expose PersistentCounter after reload")));
		ASSERT_THAT(IsNotNull(GetValueAfterReload, TEXT("Soft reload lifecycle test case should still expose GetValue after reload")));

		int32 BeginPlayCountAfterReload = 0;
		ASSERT_THAT(IsTrue(
			AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, ExistingActor, TEXT("BeginPlayCount"), BeginPlayCountAfterReload),
			TEXT("Soft reload lifecycle test case should read BeginPlayCount after reload")));

		ASSERT_THAT(AreEqual(
			1,
			BeginPlayCountAfterReload,
			TEXT("Soft reload lifecycle test case should not replay BeginPlay on the live actor after reload")));

		int32 PersistentCounterAfterReload = 0;
		ASSERT_THAT(IsTrue(
			AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, ExistingActor, TEXT("PersistentCounter"), PersistentCounterAfterReload),
			TEXT("Soft reload lifecycle test case should read PersistentCounter after reload")));

		ASSERT_THAT(AreEqual(
			41,
			PersistentCounterAfterReload,
			TEXT("Soft reload lifecycle test case should preserve the live actor runtime state after reload")));

		ASSERT_THAT(IsTrue(ExecuteGetValue(
			*TestRunner,
			ExistingActor,
			GetValueAfterReload,
			42,
			TEXT("Soft reload lifecycle test case after reload"))));
		TestRunner->AddInfo(TEXT("Retained Actor reload lifecycle: originalAssertions=22 originalScripts=2 realActor=1 sameClass=1 begunPlay=1 beginCount=1 persistent=41 oldCall=41 newCall=42"));
	}
};

TEST_CASE("AngelscriptBind.Game.ReloadLifecycle.DoesNotReplayBeginPlayOnLiveActor", "[Game][ReloadLifecycle]")
{
	FBindFixture_RuntimeReloadLifecycleTests_ReloadLifecycle_0 FixtureInstance;
	FixtureInstance.DoesNotReplayBeginPlayOnLiveActor();
}

#undef ASTEST_AS
#endif
