#include "BindTestHarness.h"
#if WITH_AS_DEBUGSERVER
#include "Bindings/DebuggerTestClientHelper.h"
#endif

#include "Core/AngelscriptEngine.h"
#include "Debugging/AngelscriptDebugServer.h"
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

		bool StartFromInlineFiles(const TArray<TPair<FString, FString>>& Files, FString& OutError, int32 DebugPort = 0)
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
			return StartFromDirectory(TempRoot, OutError, DebugPort);
		}

		bool StartFromDirectory(const FString& Directory, FString& OutError, int32 DebugPort = 0)
		{
			FAngelscriptEngineStartupRequest Req{true, true};
			Req.SourceRoots.Add(Directory);
			Req.ScriptPackageName = TEXT("/Script/ASScriptSuite_") + Id;
			if (DebugPort > 0)
			{
				Req.DebugServerPort = DebugPort;
			}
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
			FPaths::ConvertRelativePathToFull(FPaths::ProjectPluginsDir() / TEXT("Angelscript/Tests/TestCode/TestSuite/Game")),
			FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Plugins/Angelscript/Tests/TestCode/TestSuite/Game")),
			FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::GetPath(FPlatformProcess::ExecutablePath()), TEXT("../../../Plugins/Angelscript/Tests/TestCode/TestSuite/Game"))),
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

TEST_CASE("AngelscriptBind.ScriptSuite.ComplexIO.ContextLogCaptureThrowsAndWaitUntil", "[ScriptSuite][ComplexIO]")
{
	using namespace AngelscriptBindTests::ScriptSuiteRunner;

	const FString Source = TEXT(R"AS(
struct FTableRow
{
	FString Name;
	int Input = 0;
	int Expected = 0;
}

FTableRow MakeRow(const FString& Name, int Input, int Expected)
{
	FTableRow Row;
	Row.Name = Name;
	Row.Input = Input;
	Row.Expected = Expected;
	return Row;
}

UCLASS()
class AWaitUntilProbeActor : AActor
{
	UPROPERTY()
	int TickCount = 0;

	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCount += 1;
	}
}

class UComplexIOSelfTestSuite : UAngelscriptTestSuite
{
	AWaitUntilProbeActor Probe;
	int Counter = 0;

	void Helper_ThrowExpected()
	{
		Throw("ExpectedComplexIOFault");
	}

	void Helper_NoThrow()
	{
		int V = 1 + 1;
	}

	bool Pred_ProbeReachedThree()
	{
		if (Probe != nullptr)
		{
			FAngelscriptTest::TickActor(Probe, 0.016f, 1);
		}
		return Probe != nullptr && Probe.TickCount >= 3;
	}

	bool Pred_AlwaysFalse()
	{
		Counter += 1;
		return false;
	}

	void Test_01_ContextStackAnnotatesDataDrivenFailure()
	{
		TArray<FTableRow> Rows;
		Rows.Add(MakeRow("Alpha", 2, 4));
		Rows.Add(MakeRow("Beta", 3, 999));

		for (int i = 0; i < Rows.Num(); ++i)
		{
			PushContext("row=" + i + ":" + Rows[i].Name);
			PushContext("field=Expected");
			AssertEquals(Rows[i].Expected, Rows[i].Input * 2, "RowMismatch");
			PopContext();
			PopContext();
		}
	}

	void Test_02_ContextStackClearedBetweenMethods()
	{
		AssertEquals(1, 2, "PlainFailureWithoutContext");
	}

	void Test_03_AssertThrowsPassAndContextOnFail()
	{
		AssertThrows(FName("Helper_ThrowExpected"), "ExpectedComplexIOFault");
		PushContext("throws-case=MissingFault");
		AssertThrows(FName("Helper_NoThrow"), "Anything");
		PopContext();
	}

	void Test_04_LogCapturePass()
	{
		BeginLogCapture();
		Log("SelfTest_CapturedLogToken_42");
		AssertLogContains("SelfTest_CapturedLogToken_42");
		EndLogCapture();
	}

	void Test_05_LogCaptureMissingFailsAndAutoDetaches()
	{
		BeginLogCapture();
		Log("SelfTest_UnrelatedLog");
		AssertLogContains("SelfTest_NeverEmittedToken", "MissingLogDiag");
	}

	void Test_06_TickFramesAndWaitUntilPass()
	{
		FAngelscriptTest::CreateTestWorld();
		AActor Spawned = FAngelscriptTest::SpawnActor(AWaitUntilProbeActor::StaticClass());
		Probe = Cast<AWaitUntilProbeActor>(Spawned);
		AssertNotNull(Probe);
		FAngelscriptTest::BeginPlay(Probe);

		TickFrames(1, 0.016f);
		FAngelscriptTest::TickActor(Probe, 0.016f, 1);
		AssertEquals(1, Probe.TickCount);

		WaitUntil(FName("Pred_ProbeReachedThree"), 5, 0.016f);
		AssertEquals(3, Probe.TickCount);
	}

	void Test_07_WaitUntilTimeoutFails()
	{
		Counter = 0;
		PushContext("wait-case=NeverReady");
		WaitUntil(FName("Pred_AlwaysFalse"), 4, 0.016f, "TimeoutDiag");
		PopContext();
	}
}
)AS");

	FScopedScriptDirRuntime Runner;
	FString Error;
	REQUIRE(Runner.StartFromInlineFiles({{TEXT("ComplexIOSelfTest.as"), Source}}, Error));

	FAngelscriptScriptTestRunOptions Options;
	Options.bRequireCommandletContext = false;
	FAngelscriptScriptTestRunSummary Summary;
	const bool bAllOk = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);
	CHECK_FALSE(bAllOk);
	CHECK(Summary.Selected == 7);
	CHECK(Summary.Passed == 2);
	CHECK(Summary.Failed == 5);

	auto FindCase = [&Summary](const TCHAR* MethodName) -> const FAngelscriptScriptTestCaseResult*
	{
		return Summary.Cases.FindByPredicate(
			[MethodName](const FAngelscriptScriptTestCaseResult& Case)
			{
				return Case.MethodName == MethodName;
			});
	};

	// 1. Data-driven failure includes nested [row=1:Beta > field=Expected] context prefix.
	const FAngelscriptScriptTestCaseResult* ContextFail = FindCase(TEXT("Test_01_ContextStackAnnotatesDataDrivenFailure"));
	REQUIRE(ContextFail != nullptr);
	CHECK_FALSE(ContextFail->bPassed);
	REQUIRE(!ContextFail->Errors.IsEmpty());
	CHECK(ContextFail->Errors[0].Contains(TEXT("[row=1:Beta > field=Expected]")));
	CHECK(ContextFail->Errors[0].Contains(TEXT("RowMismatch")));

	// 2. Stale context from Test_01 does not leak into Test_02.
	const FAngelscriptScriptTestCaseResult* CleanFail = FindCase(TEXT("Test_02_ContextStackClearedBetweenMethods"));
	REQUIRE(CleanFail != nullptr);
	CHECK_FALSE(CleanFail->bPassed);
	REQUIRE(!CleanFail->Errors.IsEmpty());
	CHECK_FALSE(CleanFail->Errors[0].Contains(TEXT("row=1:Beta")));
	CHECK(CleanFail->Errors[0].Contains(TEXT("PlainFailureWithoutContext")));

	// 3. AssertThrows passes on expected throw and includes PushContext on missing throw failure.
	const FAngelscriptScriptTestCaseResult* ThrowsCase = FindCase(TEXT("Test_03_AssertThrowsPassAndContextOnFail"));
	REQUIRE(ThrowsCase != nullptr);
	CHECK_FALSE(ThrowsCase->bPassed);
	REQUIRE(!ThrowsCase->Errors.IsEmpty());
	CHECK(ThrowsCase->Errors[0].Contains(TEXT("[throws-case=MissingFault]")));
	CHECK(ThrowsCase->Errors[0].Contains(TEXT("AssertThrows")));

	// 4. Log capture passes when log matches.
	const FAngelscriptScriptTestCaseResult* LogPass = FindCase(TEXT("Test_04_LogCapturePass"));
	REQUIRE(LogPass != nullptr);
	CHECK(LogPass->bPassed);

	// 5. Log capture fails when substring is missing and auto-detaches without leaking GLog device.
	const FAngelscriptScriptTestCaseResult* LogFail = FindCase(TEXT("Test_05_LogCaptureMissingFailsAndAutoDetaches"));
	REQUIRE(LogFail != nullptr);
	CHECK_FALSE(LogFail->bPassed);
	REQUIRE(!LogFail->Errors.IsEmpty());
	CHECK(LogFail->Errors[0].Contains(TEXT("AssertLogContains")));
	CHECK(LogFail->Errors[0].Contains(TEXT("SelfTest_NeverEmittedToken")));
	CHECK(LogFail->Errors[0].Contains(TEXT("MissingLogDiag")));

	// 6. TickFrames + WaitUntil pass within frame budget.
	const FAngelscriptScriptTestCaseResult* WaitPass = FindCase(TEXT("Test_06_TickFramesAndWaitUntilPass"));
	REQUIRE(WaitPass != nullptr);
	CHECK(WaitPass->bPassed);

	// 7. WaitUntil fails on timeout with context prefix and frame diagnostic.
	const FAngelscriptScriptTestCaseResult* WaitFail = FindCase(TEXT("Test_07_WaitUntilTimeoutFails"));
	REQUIRE(WaitFail != nullptr);
	CHECK_FALSE(WaitFail->bPassed);
	REQUIRE(!WaitFail->Errors.IsEmpty());
	CHECK(WaitFail->Errors[0].Contains(TEXT("[wait-case=NeverReady]")));
	CHECK(WaitFail->Errors[0].Contains(TEXT("WaitUntil")));
	CHECK(WaitFail->Errors[0].Contains(TEXT("4 frame(s)")));
	CHECK(WaitFail->Errors[0].Contains(TEXT("TimeoutDiag")));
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
	const FString DebugPortEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_DEBUG_PORT"));
	const FString WaitDebuggerEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_WAIT_FOR_DEBUGGER"));
	const FString WaitTimeoutEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_SCRIPT_TEST_WAIT_TIMEOUT"));

	int32 DebugPort = 0;
	if (!DebugPortEnv.IsEmpty())
	{
		LexTryParseString(DebugPort, *DebugPortEnv);
	}
	const bool bWaitForDebugger = WaitDebuggerEnv == TEXT("1") || WaitDebuggerEnv.Equals(TEXT("true"), ESearchCase::IgnoreCase);
	double WaitTimeoutSeconds = 60.0;
	if (!WaitTimeoutEnv.IsEmpty())
	{
		LexTryParseString(WaitTimeoutSeconds, *WaitTimeoutEnv);
	}
	if (bWaitForDebugger && DebugPort <= 0)
	{
		DebugPort = 27099;
	}

	FScopedScriptDirRuntime Runner;
	FString CompileError;
	const bool bCompiled = Runner.StartFromDirectory(ScriptDir, CompileError, DebugPort);
	if (!bCompiled)
	{
		FAIL_CHECK(TCHAR_TO_UTF8(*FString::Printf(TEXT("Failed to compile script suites in '%s': %s"), *ScriptDir, *CompileError)));
		return;
	}

#if WITH_AS_DEBUGSERVER
	if (bWaitForDebugger && Runner.Runtime.DebugServer != nullptr)
	{
		if (!Runner.Runtime.DebugServer->IsListening())
		{
			UE_LOG(Angelscript, Error, TEXT("Angelscript DAP server failed to bind port %d; cannot wait for debugger."), DebugPort);
		}
		else
		{
			UE_LOG(Angelscript, Display, TEXT("Angelscript DAP server listening on port %u; waiting for debugger client..."),
				Runner.Runtime.DebugServer->GetListeningPort());
			if (!Runner.Runtime.DebugServer->WaitForClientAttached(WaitTimeoutSeconds))
			{
				UE_LOG(Angelscript, Warning, TEXT("Timed out waiting for DAP debugger client after %.1f seconds; continuing test execution."), WaitTimeoutSeconds);
			}
		}
	}
#endif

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

#if WITH_AS_DEBUGSERVER
TEST_CASE("AngelscriptBind.ScriptSuite.Debugger.WaitAndHitBreakpointInSuite", "[ScriptSuite][Debugger]")
{
	using namespace AngelscriptBindTests::ScriptSuiteRunner;
	using namespace AngelscriptDebuggerTest;

	const FString Source = TEXT(
		"UCLASS()\n"
		"class UDebuggableScriptSuite : UAngelscriptTestSuite\n"
		"{\n"
		"    UFUNCTION()\n"
		"    void Test_HitBreakpointInSuite()\n"
		"    {\n"
		"        int Value = 21;\n"
		"        int Doubled = Value * 2;\n"
		"        AssertTrue(Doubled == 42);\n"
		"    }\n"
		"}\n"
	);

	const int32 DebugPort = AllocTestDebugPort();
	FScopedScriptDirRuntime Runner;
	FString CompileError;
	const bool bStarted = Runner.StartFromInlineFiles({ { TEXT("DebuggableSuite.as"), Source } }, CompileError, DebugPort);
	INFO(TCHAR_TO_UTF8(*CompileError));
	REQUIRE(bStarted);
	REQUIRE(Runner.Runtime.DebugServer != nullptr);
	REQUIRE(Runner.Runtime.DebugServer->IsListening());
	Runner.Runtime.DebugServer->MaxPauseTimeoutSeconds = 5.0f;

	const uint16 ActualPort = Runner.Runtime.DebugServer->GetListeningPort();
	const FString ScriptPath = FPaths::ConvertRelativePathToFull(Runner.TempRoot / TEXT("DebuggableSuite.as"));

	std::atomic<bool> bHitBreakpoint{ false };
	std::atomic<bool> bBpVerified{ false };
	std::atomic<int32> BpResolvedLine{ -1 };
	FString BpMessage;
	FString ObservedValue;

	std::thread DapClientThread([&]()
	{
		FLoopbackDapClient Client;
		if (!Client.Connect(ActualPort, nullptr, 3.0))
		{
			return;
		}
		TSharedPtr<FJsonObject> Resp;
		TSharedPtr<FJsonObject> Evt;
		if (!Client.SendAndExpectSuccess(TEXT("initialize"), nullptr, Resp, 3.0)) return;
		if (!Client.SendAndExpectSuccess(TEXT("attach"), nullptr, Resp, 3.0)) return;
		if (!Client.WaitForEvent(TEXT("initialized"), Evt, 3.0)) return;
		// Line 8: `int Doubled = Value * 2;`
		if (!Client.SetBreakpoints(ScriptPath, { { 8, TEXT(""), TEXT("") } }, Resp, nullptr, 3.0)) return;
		if (Resp.IsValid())
		{
			const auto& Bps = Resp->GetObjectField(TEXT("body"))->GetArrayField(TEXT("breakpoints"));
			if (Bps.Num() > 0)
			{
				const auto BpObj = Bps[0]->AsObject();
				bBpVerified.store(BpObj->GetBoolField(TEXT("verified")));
				BpResolvedLine.store(BpObj->GetIntegerField(TEXT("line")));
				BpObj->TryGetStringField(TEXT("message"), BpMessage);
			}
		}
		if (!Client.SendAndExpectSuccess(TEXT("configurationDone"), nullptr, Resp, 3.0)) return;

		if (Client.WaitForEvent(TEXT("stopped"), Evt, 5.0))
		{
			bHitBreakpoint.store(Evt->GetObjectField(TEXT("body"))->GetStringField(TEXT("reason")) == TEXT("breakpoint"));

			TSharedRef<FJsonObject> EvalArgs = MakeShared<FJsonObject>();
			EvalArgs->SetStringField(TEXT("expression"), TEXT("Value"));
			EvalArgs->SetNumberField(TEXT("frameId"), 0);
			if (Client.SendAndExpectSuccess(TEXT("evaluate"), EvalArgs, Resp, 3.0))
			{
				ObservedValue = Resp->GetObjectField(TEXT("body"))->GetStringField(TEXT("result"));
			}

			Client.SendAndExpectSuccess(TEXT("continue"), nullptr, Resp, 3.0);
		}
	});

	const bool bAttached = Runner.Runtime.DebugServer->WaitForClientAttached(5.0);
	REQUIRE(bAttached);
	CHECK(Runner.Runtime.DebugServer->bIsDebugging);
	CHECK(Runner.Runtime.DebugServer->BreakpointCount == 1);

	FAngelscriptScriptTestRunOptions Options;
	Options.bRequireCommandletContext = false;
	FAngelscriptScriptTestRunSummary Summary;
	const bool bPassed = RunAngelscriptScriptTests(Runner.Runtime, Options, &Summary);

	if (DapClientThread.joinable())
	{
		DapClientThread.join();
	}

	INFO("ScriptPath=" << TCHAR_TO_UTF8(*ScriptPath)
		<< " BpVerified=" << bBpVerified.load()
		<< " BpLine=" << BpResolvedLine.load()
		<< " BpMsg=" << TCHAR_TO_UTF8(*BpMessage));
	REQUIRE(bPassed);
	REQUIRE(Summary.Passed == 1);
	REQUIRE(bHitBreakpoint.load());
	REQUIRE(ObservedValue == TEXT("21"));
}
#endif // WITH_AS_DEBUGSERVER
