#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

TEST_CLASS_WITH_FLAGS(Startup, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
public:
	TEST_METHOD(ConstructionDoesNotAllocate)
	{
		FAngelscriptRuntime Runtime;
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Stopped, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(AreEqual(uint32(0), Runtime.GetNativeEngineCreateCount()));
	}

	TEST_METHOD(WaitsForHostModules)
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start();
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::WaitingForHost, Runtime.GetState()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
		ASSERT_THAT(IsFalse(Runtime.CanTick()));
	}

	TEST_METHOD(HostPhaseCreatesExplicitNativeOwner)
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

	TEST_METHOD(RepeatedNotificationsKeepOneOwner)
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

	TEST_METHOD(FailedHostPhaseDoesNotAllocate)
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

	TEST_METHOD(PreparationFailureRetainsDiagnostic)
	{
		FAngelscriptRuntime Runtime;
		Runtime.FailHostPreparationForTesting(TEXT("injected host preparation failure"));
		Runtime.Start({true, false});
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::Failed, Runtime.GetState()));
		ASSERT_THAT(AreEqual(FString(TEXT("injected host preparation failure")), Runtime.GetDiagnostic()));
		ASSERT_THAT(IsNull(Runtime.GetScriptEngine()));
	}

	TEST_METHOD(EngineInitDoesNotPublishMissingScripts)
	{
		FAngelscriptRuntime Runtime;
		Runtime.Start({true, false});
		Runtime.NotifyEngineInitialized();
		ASSERT_THAT(IsTrue(Runtime.HasEngineInitialization()));
		ASSERT_THAT(AreEqual(EAngelscriptRuntimeState::HostReady, Runtime.GetState()));
		ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(IsFalse(Runtime.CanTick()));
	}

	TEST_METHOD(StopReleasesOwnerExactlyOnce)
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

	TEST_METHOD(ExplicitRestartCreatesFreshOwner)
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

	TEST_METHOD(SourceReloadDoesNotRetryFailedHostPreparation)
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

#endif
