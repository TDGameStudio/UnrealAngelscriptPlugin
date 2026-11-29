#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Subsystem/ScriptGameInstanceSubsystem.h"
#include "Subsystem/ScriptWorldSubsystem.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeSubsystemReloadTests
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


    struct FRuntimeSubsystemReloadFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/subsystem-soft-reload") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* SDK = nullptr;
        FString Filename;
        FString SourceFile;
        TWeakObjectPtr<UObject> FirstInstance;
        UClass* FirstClass = nullptr;
        explicit FRuntimeSubsystemReloadFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        bool Write(FName ModuleName, const FString& InFilename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(InFilename) != ModuleName.ToString()) return false;
            Filename = InFilename; SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename);
            FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true)
                && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool CheckOwner()
        {
            return Test.TestTrue(TEXT("Subsystem reload keeps its ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Subsystem source count"), Runtime.GetDiscoveredSourceCount(), 1)
                && Test.TestEqual(TEXT("Subsystem module count"), Runtime.GetPublishedModuleCount(), 1)
                && Test.TestEqual(TEXT("Subsystem SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Subsystem SDK stays alive"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime stays dormant"), FAngelscriptEngine::IsInitialized());
        }
        void DiscardModule(const TCHAR*)
        {
            Runtime.Stop();
            Test.TestEqual(TEXT("The subsystem owner releases its only SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("SubsystemReloadStopped File=%s Creates=%u Releases=%u"), *Filename,
                Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FRuntimeSubsystemReloadFixture* Fixture, FName ModuleName,
        const FString& Filename, const FString& Source)
    {
        if (!Fixture || !Fixture->Write(ModuleName, Filename, Source)) return false;
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture->Root);
        Request.ScriptPackageName = TEXT("/Script/ASSubsystemReload_") + Fixture->Id;
        Fixture->Runtime.Start(Request); Fixture->SDK = Fixture->Runtime.GetScriptEngine();
        if (!Fixture->Runtime.IsReady()) { Fixture->Test.AddInfo(TEXT("SubsystemReloadStartupFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        Fixture->Test.AddInfo(FString::Printf(TEXT("SubsystemReloadInitial File=%s SourceFile=%s Sources=1 Modules=1 Creates=1"), *Filename, *Fixture->SourceFile));
        return Fixture->CheckOwner();
    }
    static bool CompileModuleWithResult(FRuntimeSubsystemReloadFixture* Fixture, ECompileType Type, FName ModuleName,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || Type != ECompileType::SoftReloadOnly || !Fixture->Write(ModuleName, Filename, Source)) return false;
        const auto Actual = Fixture->Runtime.ReloadSources();
        if (Actual != EAngelscriptSourceReloadResult::Applied)
        { Fixture->Test.AddInfo(TEXT("SubsystemReloadFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->CheckOwner()) return false;
        Result = ECompileResult::FullyHandled;
        Fixture->Test.AddInfo(FString::Printf(TEXT("SubsystemReloadApplied File=%s SameSDK=1 Sources=1 Modules=1 Creates=1 Releases=0"), *Filename));
        return true;
    }
    static UClass* FindGeneratedClass(FRuntimeSubsystemReloadFixture* Fixture, FName Name)
    { return Fixture->Runtime.FindScriptClass(Name.ToString()); }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return Class ? Class->FindFunctionByName(FName(Name)) : nullptr; }
    static bool ExecuteGeneratedIntEventOnGameThread(FRuntimeSubsystemReloadFixture* Fixture, UObject* Instance, UFunction* Function, int32& Out)
    {
        if (!IsInGameThread() || !Fixture || !Instance || !Function || !Fixture->CheckOwner()) return false;
        if (!Fixture->FirstInstance.IsValid()) { Fixture->FirstInstance = Instance; Fixture->FirstClass = Instance->GetClass(); }
        if (!Fixture->Test.TestTrue(TEXT("The original subsystem instance and class survive the body edit"),
                Fixture->FirstInstance.Get() == Instance && Fixture->FirstClass == Instance->GetClass())) return false;
        auto* Context = FAngelscriptEngine::TryGetByScriptEngine(Fixture->SDK);
        auto* Return = CastField<FIntProperty>(Function->GetReturnProperty());
        if (!Context || !Return) return false;
        FStructOnScope Parameters(Function);
        FAngelscriptEngineScope Scope(*Context, Instance);
        Instance->ProcessEvent(Function, Parameters.GetStructMemory());
        Out = Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
        Fixture->Test.AddInfo(FString::Printf(TEXT("SubsystemReloadValue File=%s Value=%d SameObject=1 SameClass=1 SameSDK=1"), *Fixture->Filename, Out));
        return true;
    }
}
using namespace AngelscriptRuntimeSubsystemReloadTests;
#define ASTEST_AS(SourceLiteral) AngelscriptRuntimeSubsystemReloadTests::NormalizeInlineASSource(TEXT(SourceLiteral))

// Preserve the original manual subsystem instances and body-reload assertions.
// Automatic subsystem discovery and PIE are independent coverage.
struct FBindFixture_RuntimeSubsystemSoftReloadTests_SubsystemSoftReload_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SubsystemSoftReload = FBindFixture_RuntimeSubsystemSoftReloadTests_SubsystemSoftReload_0;

private:
	inline static const FName WorldSubsystemModuleName = FName(TEXT("HotReloadSubsystemWorld"));
	inline static const FString WorldSubsystemFilename = FString(TEXT("HotReloadSubsystemWorld.as"));
	inline static const FName WorldSubsystemClassName = FName(TEXT("UHotReloadWorldSubsystemTarget"));

	inline static const FName GameInstanceSubsystemModuleName = FName(TEXT("HotReloadSubsystemGameInstance"));
	inline static const FString GameInstanceSubsystemFilename = FString(TEXT("HotReloadSubsystemGameInstance.as"));
	inline static const FName GameInstanceSubsystemClassName = FName(TEXT("UHotReloadGameInstanceSubsystemTarget"));

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static UObject* NewSubsystemInstance(FAutomationTestBase& Test, UClass* SubsystemClass, UObject* Outer, const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(SubsystemClass, *FString::Printf(TEXT("%s should have a generated subsystem class"), Context)))
		{
			return nullptr;
		}

		if (!LocalAssert.IsNotNull(Outer, *FString::Printf(TEXT("%s should have a subsystem outer"), Context)))
		{
			return nullptr;
		}

		UObject* Instance = NewObject<UObject>(Outer, SubsystemClass);
		if (!LocalAssert.IsNotNull(Instance, *FString::Printf(TEXT("%s should create a subsystem instance"), Context)))
		{
			return nullptr;
		}

		return Instance;
	}

	static bool ExecuteSubsystemValue(
		FAutomationTestBase& Test,
		FRuntimeSubsystemReloadFixture& Engine,
		UObject* Instance,
		UClass* OwnerClass,
		int32 ExpectedValue,
		const TCHAR* Context)
	{
		FNoDiscardAsserter LocalAssert(Test);
		if (!LocalAssert.IsNotNull(Instance, *FString::Printf(TEXT("%s should have an instance"), Context)))
		{
			return false;
		}

		UFunction* GetValueFunction = AngelscriptRuntimeSubsystemReloadTests::FindGeneratedFunction(OwnerClass, TEXT("GetValue"));
		if (!LocalAssert.IsNotNull(GetValueFunction, *FString::Printf(TEXT("%s should expose GetValue"), Context)))
		{
			return false;
		}

		int32 ActualValue = 0;
		if (!LocalAssert.IsTrue(
				ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, GetValueFunction, ActualValue),
				*FString::Printf(TEXT("%s should execute GetValue"), Context)))
		{
			return false;
		}

		return LocalAssert.AreEqual(ExpectedValue, ActualValue, *FString::Printf(TEXT("%s should observe the expected value"), Context));
	}

public:
	void WorldSubsystemSoftReloadUpdatesCallableBehavior()
	{
		FRuntimeSubsystemReloadFixture Engine(*TestRunner);

		TStrongObjectPtr<UWorld> TestWorldOuter(NewObject<UWorld>(GetTransientPackage(), TEXT("HotReloadWorldSubsystemOuter")));
		ASSERT_THAT(IsNotNull(TestWorldOuter.Get(), TEXT("World subsystem hot reload test should create a world outer")));
		TStrongObjectPtr<UObject> SubsystemInstance;

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*WorldSubsystemModuleName.ToString());
			SubsystemInstance.Reset();
			if (TestWorldOuter.IsValid())
			{
				TestWorldOuter->MarkAsGarbage();
				TestWorldOuter.Reset();
			}
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadWorldSubsystemTarget : UScriptWorldSubsystem
			{
				UFUNCTION()
				int GetValue()
				{
					return 41;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, WorldSubsystemModuleName, WorldSubsystemFilename, ReloadV1Source),
			TEXT("Initial world subsystem hot reload module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, WorldSubsystemClassName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("World subsystem class should exist before reload")));
		ASSERT_THAT(IsTrue(ClassBeforeReload->IsChildOf(UScriptWorldSubsystem::StaticClass()), TEXT("Generated class should derive from UScriptWorldSubsystem")));

		SubsystemInstance.Reset(NewSubsystemInstance(*TestRunner, ClassBeforeReload, TestWorldOuter.Get(), TEXT("World subsystem V1")));
		ASSERT_THAT(IsTrue(ExecuteSubsystemValue(*TestRunner, Engine, SubsystemInstance.Get(), ClassBeforeReload, 41, TEXT("World subsystem V1"))));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadWorldSubsystemTarget : UScriptWorldSubsystem
			{
				UFUNCTION()
				int GetValue()
				{
					return 64;
				}
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, WorldSubsystemModuleName, WorldSubsystemFilename, ReloadV2Source, ReloadResult),
			TEXT("World subsystem soft reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("World subsystem soft reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, WorldSubsystemClassName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("World subsystem class should exist after reload")));
		ASSERT_THAT(AreEqual(ClassBeforeReload, ClassAfterReload, TEXT("World subsystem soft reload should preserve UClass identity")));
		ASSERT_THAT(IsTrue(ExecuteSubsystemValue(*TestRunner, Engine, SubsystemInstance.Get(), ClassAfterReload, 64, TEXT("World subsystem V2 existing instance"))));
	}

	void GameInstanceSubsystemSoftReloadUpdatesCallableBehavior()
	{
		FRuntimeSubsystemReloadFixture Engine(*TestRunner);

		TStrongObjectPtr<UGameInstance> TestGameInstanceOuter(NewObject<UGameInstance>(GetTransientPackage(), TEXT("HotReloadGameInstanceSubsystemOuter")));
		ASSERT_THAT(IsNotNull(TestGameInstanceOuter.Get(), TEXT("Game-instance subsystem hot reload test should create a game-instance outer")));
		TStrongObjectPtr<UObject> SubsystemInstance;

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*GameInstanceSubsystemModuleName.ToString());
			SubsystemInstance.Reset();
			if (TestGameInstanceOuter.IsValid())
			{
				TestGameInstanceOuter->MarkAsGarbage();
				TestGameInstanceOuter.Reset();
			}
		};

		const FString ReloadV1Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadGameInstanceSubsystemTarget : UScriptGameInstanceSubsystem
			{
				UFUNCTION()
				int GetValue()
				{
					return 13;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, GameInstanceSubsystemModuleName, GameInstanceSubsystemFilename, ReloadV1Source),
			TEXT("Initial game-instance subsystem hot reload module should compile")));

		UClass* ClassBeforeReload = FindGeneratedClass(&Engine, GameInstanceSubsystemClassName);
		ASSERT_THAT(IsNotNull(ClassBeforeReload, TEXT("Game-instance subsystem class should exist before reload")));
		ASSERT_THAT(IsTrue(ClassBeforeReload->IsChildOf(UScriptGameInstanceSubsystem::StaticClass()), TEXT("Generated class should derive from UScriptGameInstanceSubsystem")));

		SubsystemInstance.Reset(NewSubsystemInstance(*TestRunner, ClassBeforeReload, TestGameInstanceOuter.Get(), TEXT("Game-instance subsystem V1")));
		ASSERT_THAT(IsTrue(ExecuteSubsystemValue(*TestRunner, Engine, SubsystemInstance.Get(), ClassBeforeReload, 13, TEXT("Game-instance subsystem V1"))));

		const FString ReloadV2Source = ASTEST_AS(R"AS(
			UCLASS()
			class UHotReloadGameInstanceSubsystemTarget : UScriptGameInstanceSubsystem
			{
				UFUNCTION()
				int GetValue()
				{
					return 31;
				}
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, GameInstanceSubsystemModuleName, GameInstanceSubsystemFilename, ReloadV2Source, ReloadResult),
			TEXT("Game-instance subsystem soft reload should compile")));
		ASSERT_THAT(IsTrue(IsHandledReloadResult(ReloadResult), TEXT("Game-instance subsystem soft reload should be handled")));

		UClass* ClassAfterReload = FindGeneratedClass(&Engine, GameInstanceSubsystemClassName);
		ASSERT_THAT(IsNotNull(ClassAfterReload, TEXT("Game-instance subsystem class should exist after reload")));
		ASSERT_THAT(AreEqual(ClassBeforeReload, ClassAfterReload, TEXT("Game-instance subsystem soft reload should preserve UClass identity")));
		ASSERT_THAT(IsTrue(ExecuteSubsystemValue(*TestRunner, Engine, SubsystemInstance.Get(), ClassAfterReload, 31, TEXT("Game-instance subsystem V2 existing instance"))));
	}
};

TEST_CASE("AngelscriptBind.Game.SubsystemSoftReload.WorldSubsystemSoftReloadUpdatesCallableBehavior", "[Game][SubsystemSoftReload]")
{
	FBindFixture_RuntimeSubsystemSoftReloadTests_SubsystemSoftReload_0 FixtureInstance;
	FixtureInstance.WorldSubsystemSoftReloadUpdatesCallableBehavior();
}
TEST_CASE("AngelscriptBind.Game.SubsystemSoftReload.GameInstanceSubsystemSoftReloadUpdatesCallableBehavior", "[Game][SubsystemSoftReload]")
{
	FBindFixture_RuntimeSubsystemSoftReloadTests_SubsystemSoftReload_0 FixtureInstance;
	FixtureInstance.GameInstanceSubsystemSoftReloadUpdatesCallableBehavior();
}


#undef ASTEST_AS
#endif
