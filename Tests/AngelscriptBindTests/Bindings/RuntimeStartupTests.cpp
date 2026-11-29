#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"

#if WITH_ANGELSCRIPT_TESTS

struct FBindFixture_RuntimeStartupTests_Startup_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using Startup = FBindFixture_RuntimeStartupTests_Startup_0;

public:
	void ConstructionDoesNotAllocate()
	{
		FAngelscriptRuntime Runtime;
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Stopped, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineCreateCount()));
	}

	void WaitsForHostModules()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start();
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::WaitingForHost, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsFalse(Runtime.CanTick()));
	}

	void HostPhaseCreatesExplicitNativeOwner()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start();
		Runtime.NotifyHostModulesLoaded(true);
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::HostReady, Runtime.GetState()));
		ASSERT_THAT(IsNotNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineCreateCount()));
		ASSERT_THAT(IsNull(FAngelscriptEngine::TryGetCurrentEngine()));
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
	}

	void RepeatedNotificationsKeepOneOwner()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start({true, false});
		auto* First = Runtime.GetScriptEngine();
		ASSERT_THAT(IsNotNull(First));
		Runtime.Start({true, true});
		Runtime.NotifyHostModulesLoaded(true);
		Runtime.NotifyHostModulesLoaded(true);
		ASSERT_THAT(IsTrue(First == Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineCreateCount()));
	}

	void FailedHostPhaseDoesNotAllocate()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start();
		Runtime.NotifyHostModulesLoaded(false);
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(IsFalse(Runtime.GetDiagnostic().IsEmpty()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineCreateCount()));
		Runtime.NotifyHostModulesLoaded(true);
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
	}

	void PreparationFailureRetainsDiagnostic()
	{
		FAngelscriptRuntime Runtime;
		Runtime.FailHostPreparationForTesting(TEXT("injected host preparation failure"));
		Runtime.Start({true, false});
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(AreEqual(FString(TEXT("injected host preparation failure")), Runtime.GetDiagnostic()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
	}

	void EngineInitDoesNotPublishMissingScripts()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start({true, false});
		Runtime.NotifyEngineInitialized();
		ASSERT_THAT(IsTrue(Runtime.HasEngineInitialization()));
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::HostReady, Runtime.GetState()));
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(IsFalse(Runtime.CanTick()));
	}

	void StopReleasesOwnerExactlyOnce()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start({true, true});
		ASSERT_THAT(IsNotNull(Runtime.GetScriptEngine()));
		Runtime.Stop();
		Runtime.Stop();
		Runtime.NotifyHostModulesLoaded(true);
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Stopped, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsFalse(Runtime.HasEngineInitialization()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
	}

	void ExplicitRestartCreatesFreshOwner()
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start({true, false});
		Runtime.Stop();
		Runtime.Start({true, true});
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::HostReady, Runtime.GetState()));
		ASSERT_THAT(AreEqual(uint32(2), Runtime.GetNativeEngineCreateCount()));
		ASSERT_THAT(AreEqual(uint32(1), Runtime.GetNativeEngineReleaseCount()));
		ASSERT_THAT(IsTrue(Runtime.HasEngineInitialization()));
	}

	void SourceReloadDoesNotRetryFailedHostPreparation()
	{
		for (const bool bFailPreparation : {false, true})
		{
			FAngelscriptRuntime Runtime;
			FAngelscriptRuntimeStartupRequest Request;
			Request.SourceRoots.Add(TEXT("Saved"));
			if (bFailPreparation) Runtime.FailHostPreparationForTesting(TEXT("host preparation control"));
			Runtime.Start(Request);
			Runtime.NotifyHostModulesLoaded(bFailPreparation);
			const FString Diagnostic = Runtime.GetDiagnostic();
			Runtime.NotifyEngineInitialized();
			ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
			ASSERT_THAT(AreEqual(bFailPreparation ? EAngelscriptRuntimeState::PreparingHost : EAngelscriptRuntimeState::WaitingForHost, Runtime.GetStartupFailureStage()));
			ASSERT_THAT(IsTrue(Runtime.HasEngineInitialization()));
			ASSERT_THAT(IsFalse(Runtime.CanTick()));
			ASSERT_THAT(IsFalse(Runtime.CanReloadSources()));
			ASSERT_THAT(AreEqual(EAngelscriptSourceReloadResult::NotReady, Runtime.ReloadSources()));
			ASSERT_THAT(AreEqual(Diagnostic, Runtime.GetDiagnostic()));
			ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineCreateCount()));
			ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineReleaseCount()));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.Startup.ConstructionDoesNotAllocate", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.ConstructionDoesNotAllocate();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.WaitsForHostModules", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.WaitsForHostModules();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.HostPhaseCreatesExplicitNativeOwner", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.HostPhaseCreatesExplicitNativeOwner();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.RepeatedNotificationsKeepOneOwner", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.RepeatedNotificationsKeepOneOwner();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.FailedHostPhaseDoesNotAllocate", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.FailedHostPhaseDoesNotAllocate();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.PreparationFailureRetainsDiagnostic", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.PreparationFailureRetainsDiagnostic();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.EngineInitDoesNotPublishMissingScripts", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.EngineInitDoesNotPublishMissingScripts();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.StopReleasesOwnerExactlyOnce", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.StopReleasesOwnerExactlyOnce();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.ExplicitRestartCreatesFreshOwner", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.ExplicitRestartCreatesFreshOwner();
}
TEST_CASE("AngelscriptBind.Bindings.Startup.SourceReloadDoesNotRetryFailedHostPreparation", "[Bindings][Startup]")
{
	FBindFixture_RuntimeStartupTests_Startup_0 FixtureInstance;
	FixtureInstance.SourceReloadDoesNotRetryFailedHostPreparation();
}


#endif
