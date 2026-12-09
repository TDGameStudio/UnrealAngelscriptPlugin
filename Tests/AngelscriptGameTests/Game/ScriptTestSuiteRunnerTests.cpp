#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Testing/AngelscriptScriptTestAutomation.h"
#include "Testing/AngelscriptScriptTestHotReloadRunner.h"
#include "Testing/AngelscriptScriptTestRegistry.h"
#include "Testing/AngelscriptTestSettings.h"

namespace AngelscriptBindTests::ScriptSuiteRunner
{
	struct FScopedAutomationSetting
	{
		bool bPreviousValue = false;

		explicit FScopedAutomationSetting(bool bNewValue)
		{
			UAngelscriptTestSettings* Settings = GetMutableDefault<UAngelscriptTestSettings>();
			bPreviousValue = Settings->bRegisterWithUnrealAutomation;
			Settings->bRegisterWithUnrealAutomation = bNewValue;
		}

		~FScopedAutomationSetting()
		{
			GetMutableDefault<UAngelscriptTestSettings>()->bRegisterWithUnrealAutomation = bPreviousValue;
		}
	};

	struct FScopedScriptDirRuntime
	{
		FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		FString TempRoot;
		bool bOwnTempRoot = false;
		FAngelscriptEngine Runtime;

		bool StartFromInlineFiles(const TArray<TPair<FString, FString>>& Files, FString& OutError)
		{
			TempRoot = FPaths::ConvertRelativePathToFull(
				FPaths::ProjectSavedDir() / TEXT("AgentTemp/script-suite-tests") / Id);
			bOwnTempRoot = true;
			if (!IFileManager::Get().MakeDirectory(*TempRoot, true))
			{
				OutError = TEXT("Failed to create temp script directory");
				return false;
			}
			for (const TPair<FString, FString>& File : Files)
			{
				const FString FullPath = TempRoot / File.Key;
				IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
				if (!FFileHelper::SaveStringToFile(File.Value, *FullPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
				{
					OutError = FString::Printf(TEXT("Failed to write %s"), *FullPath);
					return false;
				}
			}
			return StartFromDirectory(TempRoot, OutError);
		}

		bool StartFromDirectory(const FString& Directory, FString& OutError)
		{
			FAngelscriptEngineStartupRequest Req{true, true};
			Req.SourceRoots.Add(Directory);
			Req.ScriptPackageName = TEXT("/Script/ASScriptSuite_") + Id;
			Runtime.Start(Req);
			OutError = Runtime.GetDiagnostic();
			if (!Runtime.IsReady())
			{
				return false;
			}
			DiscoverAngelscriptScriptTests(Runtime);
			return true;
		}

		~FScopedScriptDirRuntime()
		{
			Runtime.Stop();
			FAngelscriptScriptTestRegistry::Get().Rebuild({}, false);
			if (bOwnTempRoot && !TempRoot.IsEmpty())
			{
				IFileManager::Get().DeleteDirectory(*TempRoot, false, true);
			}
		}
	};

	static FString ResolveDefaultSuitesDir()
	{
		const TArray<FString> Candidates = {
			FPaths::ConvertRelativePathToFull(FPaths::ProjectPluginsDir() / TEXT("Angelscript/Tests/TestCode/Suites")),
			FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Plugins/Angelscript/Tests/TestCode/Suites")),
		};
		for (const FString& Candidate : Candidates)
		{
			if (IFileManager::Get().DirectoryExists(*Candidate))
			{
				return Candidate;
			}
		}
		return Candidates[0];
	}
}

TEST_CASE("AngelscriptBind.ScriptSuite.Registry.OptionalAutomationRegistration", "[ScriptSuite][Registry]")
{
	using namespace AngelscriptBindTests::ScriptSuiteRunner;

	const FString Source = TEXT(R"AS(
UCLASS(meta=(AngelscriptTestFlags="EditorContext;ClientContext;CommandletContext;ProductFilter"))
class URegistryToggleTestSuite : UAngelscriptTestSuite
{
	UFUNCTION(meta=(AngelscriptTest))
	void CheckFlag()
	{
		AssertTrue(true);
	}
}
)AS");

	// 1. Disabled: registry discovers suite, but Automation registers zero bridges.
	{
		FScopedAutomationSetting Disabled(false);
		FAngelscriptScriptTestAutomation::Get().Shutdown();
		CHECK(FAngelscriptScriptTestAutomation::Get().GetBridgeCount() == 0);

		FScopedScriptDirRuntime Runner;
		FString Error;
		REQUIRE(Runner.StartFromInlineFiles({{TEXT("RegistryToggle.as"), Source}}, Error));

		const auto Snapshot = FAngelscriptScriptTestRegistry::Get().GetSnapshot();
		REQUIRE(Snapshot.IsValid());
		CHECK(Snapshot->Tests.Num() == 1);
		CHECK(FAngelscriptScriptTestAutomation::Get().GetBridgeCount() == 0);
	}

	// 2. Enabled: DiscoverTests() starts Automation which subscribes to RegistryChanged and creates bridge.
	{
		FScopedAutomationSetting Enabled(true);
		FAngelscriptScriptTestAutomation::Get().Shutdown();

		FScopedScriptDirRuntime Runner;
		FString Error;
		REQUIRE(Runner.StartFromInlineFiles({{TEXT("RegistryToggleEnabled.as"), Source}}, Error));

		const auto Snapshot = FAngelscriptScriptTestRegistry::Get().GetSnapshot();
		REQUIRE(Snapshot.IsValid());
		CHECK(Snapshot->Tests.Num() == 1);
		CHECK(FAngelscriptScriptTestAutomation::Get().GetBridgeCount() >= 1);

		FAngelscriptScriptTestAutomation::Get().Shutdown();
	}
}

TEST_CASE("AngelscriptBind.ScriptSuite.SyncRunner.FilterListStopOnFailureJsonAndCommandletParams", "[ScriptSuite][SyncRunner]")
{
	using namespace AngelscriptBindTests::ScriptSuiteRunner;

	// Verify commandlet parameter parsing.
	{
		FAngelscriptScriptTestRunOptions ParsedOptions;
		FString ParsedReport;
		ParseScriptTestCommandletParams(
			TEXT("-Filter=Combat.* -List -StopOnFirstFailure -Report=Saved/AgentTemp/out.json"),
			ParsedOptions,
			ParsedReport);
		CHECK(ParsedOptions.Filter == TEXT("Combat.*"));
		CHECK(ParsedOptions.bListOnly == true);
		CHECK(ParsedOptions.bStopOnFirstFailure == true);
		CHECK(ParsedReport == TEXT("Saved/AgentTemp/out.json"));
	}

	const FString Source = TEXT(R"AS(
class USyncRunnerTestSuite : UAngelscriptTestSuite
{
	int ExecutedCount = 0;

	void Test_AlphaPasses()
	{
		ExecutedCount += 1;
		AssertEquals(2, 1 + 1);
	}

	void Test_BetaFails()
	{
		ExecutedCount += 1;
		AssertEquals(99, 1, "Intentional beta failure");
	}

	void Test_GammaPasses()
	{
		ExecutedCount += 1;
		AssertTrue(true);
	}
}
)AS");

	FScopedScriptDirRuntime Runner;
	FString Error;
	REQUIRE(Runner.StartFromInlineFiles({{TEXT("SyncRunnerSuite.as"), Source}}, Error));

	// 1. ListOnly + wildcard filter: selects only matching cases, executes 0.
	{
		FAngelscriptScriptTestRunOptions Options;
		Options.Filter = TEXT("*Passes");
		Options.bListOnly = true;
		Options.bRequireCommandletContext = false;

		FAngelscriptScriptTestRunSummary Summary;
		const bool bOk = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);
		CHECK(bOk);
		CHECK(Summary.Selected == 2);
		CHECK(Summary.Executed == 0);
		CHECK(Summary.Skipped == 2);
		CHECK(Summary.Cases.Num() == 2);
		CHECK(Summary.Cases[0].MethodName == TEXT("Test_AlphaPasses"));
		CHECK(Summary.Cases[1].MethodName == TEXT("Test_GammaPasses"));
	}

	// 2. Wildcard filter executing only passing tests.
	{
		FAngelscriptScriptTestRunOptions Options;
		Options.Filter = TEXT("*Alpha*");
		Options.bRequireCommandletContext = false;

		FAngelscriptScriptTestRunSummary Summary;
		const bool bOk = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);
		CHECK(bOk);
		CHECK(Summary.Selected == 1);
		CHECK(Summary.Executed == 1);
		CHECK(Summary.Passed == 1);
		CHECK(Summary.Failed == 0);
	}

	// 3. StopOnFirstFailure halts after Test_BetaFails and skips Test_GammaPasses.
	{
		FAngelscriptScriptTestRunOptions Options;
		Options.bStopOnFirstFailure = true;
		Options.bRequireCommandletContext = false;

		FAngelscriptScriptTestRunSummary Summary;
		const bool bOk = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);
		CHECK_FALSE(bOk);
		CHECK(Summary.Executed == 2);
		CHECK(Summary.Passed == 1);
		CHECK(Summary.Failed == 1);
		CHECK(Summary.Cases.Num() == 2);
		CHECK(Summary.Cases[1].MethodName == TEXT("Test_BetaFails"));
		CHECK_FALSE(Summary.Cases[1].Errors.IsEmpty());

		const FString Json = FormatScriptTestSummaryJson(Summary);
		CHECK(Json.Contains(TEXT("\"version\": 1")));
		CHECK(Json.Contains(TEXT("\"failed\": 1")));
		CHECK(Json.Contains(TEXT("Test_BetaFails")));
		CHECK(Json.Contains(TEXT("Intentional beta failure")));
	}
}

TEST_CASE("AngelscriptBind.ScriptSuite.DX.LineNumbersAssertNearAssertThrowsAndAutoDiscovery", "[ScriptSuite][DX]")
{
	using namespace AngelscriptBindTests::ScriptSuiteRunner;

	const FString Source = TEXT(R"AS(
class UDxVerificationSuite : UAngelscriptTestSuite
{
	int Test_IgnoredNonVoid()
	{
		return 1;
	}

	void Test_IgnoredWithArg(int X)
	{
	}

	void Helper_Throw()
	{
		int Z = 0;
		int V = 1 / Z;
	}

	void Helper_NoThrow()
	{
		int V = 1 + 1;
	}

	void Test_AutoDiscoveredNearAndThrowsPass()
	{
		AssertNear(10.0f, 10.0005f, 0.01f);
		AssertNear(20.0, 20.0005, 0.01);
		AssertThrows(FName("Helper_Throw"), "Divide by zero");
	}

	UFUNCTION(meta=(AngelscriptTest))
	void Test_BothMetaAndPrefixNotDuplicated()
	{
		AssertTrue(true);
	}

	void Test_FailingAssertionReportsFileAndLine()
	{
		AssertEquals(42, 7, "LineNumberCheck");
	}

	void Test_AssertThrowsFailsWhenNoException()
	{
		AssertThrows(FName("Helper_NoThrow"));
	}

	void Test_AssertNearFailsOutsideTolerance()
	{
		AssertNear(1.0f, 2.0f, 0.01f, "OutsideTol");
	}
}
)AS");

	FScopedScriptDirRuntime Runner;
	FString Error;
	REQUIRE(Runner.StartFromInlineFiles({{TEXT("DxSuite.as"), Source}}, Error));

	const auto Snapshot = FAngelscriptScriptTestRegistry::Get().GetSnapshot();
	REQUIRE(Snapshot.IsValid());
	// Exactly 5 tests: AutoDiscoveredNearAndThrowsPass, BothMetaAndPrefixNotDuplicated (once!),
	// FailingAssertionReportsFileAndLine, AssertThrowsFailsWhenNoException, AssertNearFailsOutsideTolerance.
	CHECK(Snapshot->Tests.Num() == 5);

	FAngelscriptScriptTestRunOptions Options;
	Options.bRequireCommandletContext = false;
	FAngelscriptScriptTestRunSummary Summary;
	const bool bAllOk = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);
	CHECK_FALSE(bAllOk);
	CHECK(Summary.Selected == 5);
	CHECK(Summary.Passed == 2);
	CHECK(Summary.Failed == 3);

	const FAngelscriptScriptTestCaseResult* LineCase = Summary.Cases.FindByPredicate(
		[](const FAngelscriptScriptTestCaseResult& C) { return C.MethodName == TEXT("Test_FailingAssertionReportsFileAndLine"); });
	REQUIRE(LineCase != nullptr);
	CHECK_FALSE(LineCase->bPassed);
	REQUIRE(!LineCase->Errors.IsEmpty());
	CHECK(LineCase->Errors[0].Contains(TEXT("DxSuite:39:")));
	CHECK_FALSE(LineCase->Errors[0].Contains(TEXT("DxSuite:39: DxSuite:39:")));
	CHECK(LineCase->Errors[0].Contains(TEXT("LineNumberCheck")));

	const FAngelscriptScriptTestCaseResult* ThrowsFailCase = Summary.Cases.FindByPredicate(
		[](const FAngelscriptScriptTestCaseResult& C) { return C.MethodName == TEXT("Test_AssertThrowsFailsWhenNoException"); });
	REQUIRE(ThrowsFailCase != nullptr);
	CHECK_FALSE(ThrowsFailCase->bPassed);
	REQUIRE(!ThrowsFailCase->Errors.IsEmpty());
	CHECK(ThrowsFailCase->Errors[0].Contains(TEXT("AssertThrows")));
	CHECK(ThrowsFailCase->Errors[0].Contains(TEXT("DxSuite:")));

	const FAngelscriptScriptTestCaseResult* NearFailCase = Summary.Cases.FindByPredicate(
		[](const FAngelscriptScriptTestCaseResult& C) { return C.MethodName == TEXT("Test_AssertNearFailsOutsideTolerance"); });
	REQUIRE(NearFailCase != nullptr);
	CHECK_FALSE(NearFailCase->bPassed);
	REQUIRE(!NearFailCase->Errors.IsEmpty());
	CHECK(NearFailCase->Errors[0].Contains(TEXT("OutsideTol")));
	CHECK(NearFailCase->Errors[0].Contains(TEXT("DxSuite:49:")));
}

TEST_CASE("AngelscriptBind.ScriptSuite.CLI.RunDirectory", "[ScriptSuite][CLI]")
{
	using namespace AngelscriptBindTests::ScriptSuiteRunner;

	FString ScriptDir = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_DIR"));
	if (ScriptDir.IsEmpty())
	{
		ScriptDir = ResolveDefaultSuitesDir();
	}
	REQUIRE(IFileManager::Get().DirectoryExists(*ScriptDir));

	FAngelscriptScriptTestRunOptions Options;
	Options.Filter = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_FILTER"));
	const FString ListEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_LIST"));
	Options.bListOnly = ListEnv == TEXT("1") || ListEnv.Equals(TEXT("true"), ESearchCase::IgnoreCase);
	const FString StopEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_STOP_ON_FAIL"));
	Options.bStopOnFirstFailure = StopEnv == TEXT("1") || StopEnv.Equals(TEXT("true"), ESearchCase::IgnoreCase);
	Options.bRequireCommandletContext = false;
	const FString ReportPath = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_REPORT"));

	FScopedScriptDirRuntime Runner;
	FString CompileError;
	const bool bCompiled = Runner.StartFromDirectory(ScriptDir, CompileError);
	if (!bCompiled)
	{
		FAIL_CHECK(TCHAR_TO_UTF8(*FString::Printf(TEXT("Failed to compile script suites in '%s': %s"), *ScriptDir, *CompileError)));
		return;
	}

	FAngelscriptScriptTestRunSummary Summary;
	const bool bPassed = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);

	for (const FAngelscriptScriptTestCaseResult& Case : Summary.Cases)
	{
		const TCHAR* Tag = Case.bSkipped ? TEXT("LIST") : (Case.bPassed ? TEXT("PASS") : TEXT("FAIL"));
		UE_LOG(Angelscript, Display, TEXT("[%s] %s (%.2f ms)"), Tag, *Case.FullName, Case.DurationMs);
		for (const FString& Err : Case.Errors)
		{
			UE_LOG(Angelscript, Error, TEXT("  %s"), *Err);
		}
	}

	if (!ReportPath.IsEmpty())
	{
		CHECK(WriteScriptTestSummaryJson(Summary, ReportPath));
	}

	CHECK(Summary.Selected > 0);
	CHECK(bPassed);
}
