#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeReloadHookTests
{
    struct FRuntimeReloadHookContext
    {
        FAutomationTestBase& Test;
        FString Label;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/reload-hook-isolation") / Id);
        FAngelscriptRuntime Runtime;
        FAngelscriptEngine* Context = nullptr;
        FRuntimeReloadHookContext(FAutomationTestBase& InTest, const TCHAR* InLabel) : Test(InTest), Label(InLabel)
        {
            const FString SourceFile = Root / TEXT("HookOwner.as");
            if (!Test.TestTrue(TEXT("Write the isolated Runtime hook-owner source"), IFileManager::Get().MakeDirectory(*Root, true)
                && FFileHelper::SaveStringToFile(TEXT("int ReloadHookOwnerValue() { return 7; }\n"), *SourceFile))) return;
            FAngelscriptRuntimeStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASReloadHook_") + Id;
            Runtime.Start(Request);
            if (!Test.TestTrue(TEXT("The new Runtime publishes the hook owner's real source"), Runtime.IsReady()))
            {
                Test.AddInfo(TEXT("ReloadHookStartupFailure: ") + Runtime.GetDiagnostic()); return;
            }
            Context = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
            if (!Test.TestNotNull(TEXT("The Runtime owns a borrowed-SDK context for its reload hooks"), Context)) return;
            bool bSourceMatches = false;
            for (const auto& Module : Context->GetActiveModules()) for (const auto& Section : Module->Code)
                bSourceMatches |= FPaths::IsSamePath(Section.AbsoluteFilename, SourceFile);
            Test.TestTrue(TEXT("The hook context belongs to the actual configured disk source"), bSourceMatches);
            Test.TestEqual(TEXT("One script source belongs to the hook owner"), Runtime.GetDiscoveredSourceCount(), 1);
            Test.TestEqual(TEXT("One module belongs to the hook owner"), Runtime.GetPublishedModuleCount(), 1);
            Test.TestEqual(TEXT("One SDK belongs to the hook owner"), Runtime.GetNativeEngineCreateCount(), uint32(1));
            Test.TestEqual(TEXT("The hook owner SDK stays alive during subscriptions"), Runtime.GetNativeEngineReleaseCount(), uint32(0));
            Test.TestFalse(TEXT("Legacy startup remains dormant"), FAngelscriptEngine::IsInitialized());
            Test.AddInfo(FString::Printf(TEXT("ReloadHookOwnerStarted Label=%s Id=%s SourceFile=%s Sources=1 Modules=1 Creates=1 Releases=0"), *Label, *Id, *SourceFile));
        }
        ~FRuntimeReloadHookContext()
        {
            Runtime.Stop(); Context = nullptr;
            Test.TestEqual(TEXT("The hook owner releases every created SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.TestNull(TEXT("Stopped hook owner has no SDK"), Runtime.GetScriptEngine());
            Test.AddInfo(FString::Printf(TEXT("ReloadHookOwnerStopped Label=%s Id=%s Creates=%u Releases=%u"), *Label, *Id,
                Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        FAngelscriptEngine* Get() const { return Context; }
        FAngelscriptEngine* operator->() const { return Context; }
        FAngelscriptEngine& operator*() const { return *Context; }
        asIScriptEngine* SDK() const { return Runtime.GetScriptEngine(); }
    };
}
using namespace AngelscriptRuntimeReloadHookTests;

// Original direct-broadcast assertions and subscription cleanup are preserved.
// Typed replacement transactions and PIE remain independent coverage.
struct FBindFixture_RuntimeReloadHookIsolationTests_ReloadHookIsolation_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
// Lightweight counter pair used by every test below: each engine gets a
// FHookCounters instance that tracks how many times each hook fires for that
// engine. Tests then broadcast on one engine's hook and assert only that
// engine's counter advanced.
struct FHookCounters
{
int32 PostReload = 0;
int32 FullReload = 0;
int32 ClassReload = 0;
int32 StructReload = 0;
int32 EnumCreated = 0;
int32 EnumChanged = 0;
int32 DelegateReload = 0;
int32 LiteralAssetReload = 0;
};

// Subscribes a counter to every hook on a single engine. RAII unsubscribes on
// destruction so the per-engine hook subscription doesn't outlive the engine.
struct FScopedAllHookSubscriptions
{
FScopedAllHookSubscriptions(FAngelscriptEngine& InEngine, FHookCounters& InCounters)
	: Engine(&InEngine)
{
	FHookCounters* Counters = &InCounters;

	PostReloadHandle = InEngine.GetOnPostReload().AddLambda(
		[Counters](bool) { ++Counters->PostReload; });
	FullReloadHandle = InEngine.GetOnFullReload().AddLambda(
		[Counters]() { ++Counters->FullReload; });
	ClassReloadHandle = InEngine.GetOnClassReload().AddLambda(
		[Counters](UClass*, UClass*) { ++Counters->ClassReload; });
	StructReloadHandle = InEngine.GetOnStructReload().AddLambda(
		[Counters](UScriptStruct*, UScriptStruct*) { ++Counters->StructReload; });
	EnumCreatedHandle = InEngine.GetOnEnumCreated().AddLambda(
		[Counters](UEnum*) { ++Counters->EnumCreated; });
	EnumChangedHandle = InEngine.GetOnEnumChanged().AddLambda(
		[Counters](UEnum*, EnumNameList) { ++Counters->EnumChanged; });
	DelegateReloadHandle = InEngine.GetOnDelegateReload().AddLambda(
		[Counters](UDelegateFunction*, UDelegateFunction*) { ++Counters->DelegateReload; });
	LiteralAssetReloadHandle = InEngine.GetOnLiteralAssetReload().AddLambda(
		[Counters](UObject*, UObject*) { ++Counters->LiteralAssetReload; });
}

~FScopedAllHookSubscriptions()
{
	if (Engine == nullptr)
	{
		return;
	}
	Engine->GetOnPostReload().Remove(PostReloadHandle);
	Engine->GetOnFullReload().Remove(FullReloadHandle);
	Engine->GetOnClassReload().Remove(ClassReloadHandle);
	Engine->GetOnStructReload().Remove(StructReloadHandle);
	Engine->GetOnEnumCreated().Remove(EnumCreatedHandle);
	Engine->GetOnEnumChanged().Remove(EnumChangedHandle);
	Engine->GetOnDelegateReload().Remove(DelegateReloadHandle);
	Engine->GetOnLiteralAssetReload().Remove(LiteralAssetReloadHandle);
}

FAngelscriptEngine* Engine = nullptr;
FDelegateHandle PostReloadHandle;
FDelegateHandle FullReloadHandle;
FDelegateHandle ClassReloadHandle;
FDelegateHandle StructReloadHandle;
FDelegateHandle EnumCreatedHandle;
FDelegateHandle EnumChangedHandle;
FDelegateHandle DelegateReloadHandle;
FDelegateHandle LiteralAssetReloadHandle;
};

public:
	// Two engines alive simultaneously. A listener bound on Engine A's hook
	// MUST NOT fire when Engine B broadcasts the same hook, and a listener on
	// Engine B MUST NOT fire when Engine A broadcasts. Pre-deglobalization
	// these would have been one process-wide multicast and both listeners
	// would always fire.
	void BroadcastOnEngineA_DoesNotFireEngineBListeners()
	{
		FRuntimeReloadHookContext EngineA(*TestRunner, TEXT("A"));
		FRuntimeReloadHookContext EngineB(*TestRunner, TEXT("B"));
		ASSERT_THAT(IsNotNull(EngineA.Get(), TEXT("MultiEngineHooks: engine A")));
		ASSERT_THAT(IsNotNull(EngineB.Get(), TEXT("MultiEngineHooks: engine B")));
		if (!TestRunner->TestTrue(TEXT("The simultaneous Runtime contexts and SDKs are distinct"), EngineA.Get() != EngineB.Get() && EngineA.SDK() != EngineB.SDK())) return;

		FHookCounters CountersA;
		FHookCounters CountersB;
		FScopedAllHookSubscriptions SubsA(*EngineA, CountersA);
		FScopedAllHookSubscriptions SubsB(*EngineB, CountersB);

		// Broadcast every hook on Engine A. Engine B's counters must stay 0.
		EngineA->GetOnPostReload().Broadcast(false);
		EngineA->GetOnFullReload().Broadcast();
		EngineA->GetOnClassReload().Broadcast(nullptr, nullptr);
		EngineA->GetOnStructReload().Broadcast(nullptr, nullptr);
		EngineA->GetOnEnumCreated().Broadcast(nullptr);
		{
			TArray<TPair<FName, int64>> Names;
			EngineA->GetOnEnumChanged().Broadcast(nullptr, Names);
		}
		EngineA->GetOnDelegateReload().Broadcast(nullptr, nullptr);
		EngineA->GetOnLiteralAssetReload().Broadcast(nullptr, nullptr);

		// Engine A's counters should each be 1.
		ASSERT_THAT(AreEqual(1, CountersA.PostReload, TEXT("MultiEngineHooks: A.PostReload")));
		ASSERT_THAT(AreEqual(1, CountersA.FullReload, TEXT("MultiEngineHooks: A.FullReload")));
		ASSERT_THAT(AreEqual(1, CountersA.ClassReload, TEXT("MultiEngineHooks: A.ClassReload")));
		ASSERT_THAT(AreEqual(1, CountersA.StructReload, TEXT("MultiEngineHooks: A.StructReload")));
		ASSERT_THAT(AreEqual(1, CountersA.EnumCreated, TEXT("MultiEngineHooks: A.EnumCreated")));
		ASSERT_THAT(AreEqual(1, CountersA.EnumChanged, TEXT("MultiEngineHooks: A.EnumChanged")));
		ASSERT_THAT(AreEqual(1, CountersA.DelegateReload, TEXT("MultiEngineHooks: A.DelegateReload")));
		ASSERT_THAT(AreEqual(1, CountersA.LiteralAssetReload, TEXT("MultiEngineHooks: A.LiteralAssetReload")));

		// Engine B's counters must NOT have advanced.
		ASSERT_THAT(AreEqual(0, CountersB.PostReload, TEXT("MultiEngineHooks: B.PostReload (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.FullReload, TEXT("MultiEngineHooks: B.FullReload (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.ClassReload, TEXT("MultiEngineHooks: B.ClassReload (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.StructReload, TEXT("MultiEngineHooks: B.StructReload (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.EnumCreated, TEXT("MultiEngineHooks: B.EnumCreated (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.EnumChanged, TEXT("MultiEngineHooks: B.EnumChanged (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.DelegateReload, TEXT("MultiEngineHooks: B.DelegateReload (no leak)")));
		ASSERT_THAT(AreEqual(0, CountersB.LiteralAssetReload, TEXT("MultiEngineHooks: B.LiteralAssetReload (no leak)")));

		// Reverse direction: broadcast on Engine B, only Engine B counters
		// should advance (pre-existing 1s on A stay at 1).
		EngineB->GetOnPostReload().Broadcast(true);
		EngineB->GetOnFullReload().Broadcast();

		ASSERT_THAT(AreEqual(1, CountersB.PostReload, TEXT("MultiEngineHooks: B.PostReload (after B broadcast)")));
		ASSERT_THAT(AreEqual(1, CountersB.FullReload, TEXT("MultiEngineHooks: B.FullReload (after B broadcast)")));
		ASSERT_THAT(AreEqual(1, CountersA.PostReload, TEXT("MultiEngineHooks: A.PostReload (no echo from B)")));
		ASSERT_THAT(AreEqual(1, CountersA.FullReload, TEXT("MultiEngineHooks: A.FullReload (no echo from B)")));
		TestRunner->AddInfo(TEXT("ReloadHooksIsolated ForwardEightHooks=1 ReversePostFull=1 DistinctSDK=1"));
	}

	// After Engine A is destroyed, broadcasting on Engine B's hook must still
	// work and must not touch any state lingering from Engine A. Pre-fix this
	// scenario could not even arise (one global delegate), but the per-engine
	// model invites teardown-order bugs (e.g. dangling lambda captures); this
	// test guards against that.
	void BroadcastOnEngineB_AfterEngineADestroyed_StillWorks()
	{
		FHookCounters CountersB;

		// Engine A is created, subscribed, then destroyed before B even starts
		// listening. Engine A's subscription must die with Engine A.
		{
			FRuntimeReloadHookContext EngineA(*TestRunner, TEXT("A"));
			ASSERT_THAT(IsNotNull(EngineA.Get(), TEXT("MultiEngineHooks: engine A (transient)")));

			FHookCounters CountersA;
			FScopedAllHookSubscriptions SubsA(*EngineA, CountersA);

			// One broadcast on A so we know A's path is functional before teardown.
			EngineA->GetOnFullReload().Broadcast();
			ASSERT_THAT(AreEqual(1, CountersA.FullReload, TEXT("MultiEngineHooks: A.FullReload pre-teardown")));

			// SubsA destructor unsubscribes; EngineA destructor releases the
			// hook container.
		}

		// Now create Engine B and verify its hooks fire normally with no
		// residue from Engine A's prior subscription (which has been gone for
		// the lifetime of Engine B).
		FRuntimeReloadHookContext EngineB(*TestRunner, TEXT("B"));
		ASSERT_THAT(IsNotNull(EngineB.Get(), TEXT("MultiEngineHooks: engine B")));
		FScopedAllHookSubscriptions SubsB(*EngineB, CountersB);

		EngineB->GetOnPostReload().Broadcast(true);
		EngineB->GetOnFullReload().Broadcast();

		ASSERT_THAT(AreEqual(1, CountersB.PostReload, TEXT("MultiEngineHooks: B.PostReload after A teardown")));
		ASSERT_THAT(AreEqual(1, CountersB.FullReload, TEXT("MultiEngineHooks: B.FullReload after A teardown")));
		TestRunner->AddInfo(TEXT("ReloadHooksAfterTeardown BPost=1 BFull=1"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ReloadHookIsolation.BroadcastOnEngineA_DoesNotFireEngineBListeners", "[Bindings][ReloadHookIsolation]")
{
	FBindFixture_RuntimeReloadHookIsolationTests_ReloadHookIsolation_0 FixtureInstance;
	FixtureInstance.BroadcastOnEngineA_DoesNotFireEngineBListeners();
}
TEST_CASE("AngelscriptBind.Bindings.ReloadHookIsolation.BroadcastOnEngineB_AfterEngineADestroyed_StillWorks", "[Bindings][ReloadHookIsolation]")
{
	FBindFixture_RuntimeReloadHookIsolationTests_ReloadHookIsolation_0 FixtureInstance;
	FixtureInstance.BroadcastOnEngineB_AfterEngineADestroyed_StillWorks();
}


#endif
