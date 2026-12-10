/*
   Runtime integration tests for UAngelscriptSettings::bEnableStaticCodeChecks
   and Clang-style warning forwarding through FAngelscriptEngine.
*/

#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS

namespace RuntimeStaticCodeChecksPrivate
{
	struct FScopedStaticCheckSettings
	{
		bool bPrevStaticChecks = false;
		bool bPrevWarningsAsErrors = false;
		bool bPrevUseClangStyle = true;

		FScopedStaticCheckSettings(bool bInStaticChecks, bool bInWarningsAsErrors, bool bInUseClangStyle = true)
		{
			UAngelscriptSettings& Settings = UAngelscriptSettings::Get();
			bPrevStaticChecks = Settings.bEnableStaticCodeChecks;
			bPrevWarningsAsErrors = Settings.bTreatAngelscriptWarningsAsErrors;
			bPrevUseClangStyle = Settings.bUseClangStyleDiagnostics;
			Settings.bEnableStaticCodeChecks = bInStaticChecks;
			Settings.bTreatAngelscriptWarningsAsErrors = bInWarningsAsErrors;
			Settings.bUseClangStyleDiagnostics = bInUseClangStyle;
		}

		~FScopedStaticCheckSettings()
		{
			UAngelscriptSettings& Settings = UAngelscriptSettings::Get();
			Settings.bEnableStaticCodeChecks = bPrevStaticChecks;
			Settings.bTreatAngelscriptWarningsAsErrors = bPrevWarningsAsErrors;
			Settings.bUseClangStyleDiagnostics = bPrevUseClangStyle;
		}
	};

	static const TCHAR* SampleScriptWithStaticIssues()
	{
		return TEXT(
			"int RuntimeStaticCheckSample()\n"
			"{\n"
			"    if (true) {}\n"
			"    return 1;\n"
			"    int DeadUnused = 2;\n"
			"}\n");
	}

	struct FStaticCheckFixture : ::AngelscriptBindTest::FBindTestFixtureBase
	{
		void RunDisabledByDefaultProducesZeroStaticWarnings()
		{
			const FScopedStaticCheckSettings Guard(false, false, true);
			AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture(*TestRunner);
			AngelscriptPreprocessorTestUtils::FCompileObservation Obs;
			const bool bCompiled = Fixture.Compile(
				FName(TEXT("StaticChecksDisabled")),
				TEXT("StaticChecksDisabled.as"),
				SampleScriptWithStaticIssues(),
				Obs);

			ASSERT_THAT(IsTrue(bCompiled));
			FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
			ASSERT_THAT(IsNotNull(Engine));
			int32 TotalDiagnostics = 0;
			for (const auto& Pair : Engine->Diagnostics)
			{
				TotalDiagnostics += Pair.Value.Diagnostics.Num();
			}
			ASSERT_THAT(AreEqual(0, TotalDiagnostics));
		}

		void RunEnabledEmitsClangWarningsWithHelpAdvice()
		{
			const FScopedStaticCheckSettings Guard(true, false, true);
			AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture(*TestRunner);
			AngelscriptPreprocessorTestUtils::FCompileObservation Obs;
			const bool bCompiled = Fixture.Compile(
				FName(TEXT("StaticChecksEnabled")),
				TEXT("StaticChecksEnabled.as"),
				SampleScriptWithStaticIssues(),
				Obs);

			ASSERT_THAT(IsTrue(bCompiled));
			FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
			ASSERT_THAT(IsNotNull(Engine));
			bool bFoundAS8001 = false;
			bool bFoundAS8002 = false;
			bool bFoundAS8003 = false;
			bool bFoundAS4201 = false;
			bool bFoundHelp = false;
			FString AllMessages;
			for (const auto& Pair : Engine->Diagnostics)
			{
				for (const FAngelscriptEngine::FDiagnostic& Diag : Pair.Value.Diagnostics)
				{
					AllMessages += Diag.Message + TEXT("\n");
					if (Diag.Message.Contains(TEXT("[AS8001]"))) bFoundAS8001 = true;
					if (Diag.Message.Contains(TEXT("[AS8002]"))) bFoundAS8002 = true;
					if (Diag.Message.Contains(TEXT("[AS8003]"))) bFoundAS8003 = true;
					if (Diag.Message.Contains(TEXT("[AS4201]"))) bFoundAS4201 = true;
					if (Diag.Message.Contains(TEXT("help:"))) bFoundHelp = true;
				}
			}
			INFO(TCHAR_TO_UTF8(*AllMessages));
			ASSERT_THAT(IsTrue(bFoundAS8001));
			ASSERT_THAT(IsTrue(bFoundAS8002));
			ASSERT_THAT(IsTrue(bFoundAS8003));
			ASSERT_THAT(IsTrue(bFoundAS4201));
			ASSERT_THAT(IsTrue(bFoundHelp));
		}

		void RunEnabledWithWarningsAsErrorsFailsCompilation()
		{
			const FScopedStaticCheckSettings Guard(true, true, true);
			AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture(*TestRunner);
			AngelscriptPreprocessorTestUtils::FCompileObservation Obs;
			const bool bCompiled = Fixture.Compile(
				FName(TEXT("StaticChecksWerror")),
				TEXT("StaticChecksWerror.as"),
				SampleScriptWithStaticIssues(),
				Obs);

			ASSERT_THAT(IsFalse(bCompiled));
			ASSERT_THAT(IsFalse(Obs.Diagnostics.IsEmpty()));
		}
	};
}

TEST_CASE("AngelscriptBind.Bindings.StaticCodeChecks.DisabledByDefaultHasZeroWarnings", "[Bindings][StaticCodeChecks]")
{
	RuntimeStaticCodeChecksPrivate::FStaticCheckFixture Fixture;
	Fixture.RunDisabledByDefaultProducesZeroStaticWarnings();
}

TEST_CASE("AngelscriptBind.Bindings.StaticCodeChecks.EnabledForwardsClangWarningsAndHelp", "[Bindings][StaticCodeChecks]")
{
	RuntimeStaticCodeChecksPrivate::FStaticCheckFixture Fixture;
	Fixture.RunEnabledEmitsClangWarningsWithHelpAdvice();
}

TEST_CASE("AngelscriptBind.Bindings.StaticCodeChecks.EnabledWithWarningsAsErrorsFailsCompile", "[Bindings][StaticCodeChecks]")
{
	RuntimeStaticCodeChecksPrivate::FStaticCheckFixture Fixture;
	Fixture.RunEnabledWithWarningsAsErrorsFailsCompilation();
}

#endif
