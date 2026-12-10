#include "TestHarness.h"

#include "Core/AngelscriptApiSearch.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptCodeMode.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/OutputDevice.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

namespace CodeModeEvalAndGuardTests_Private
{
	struct FScopedTempScriptRoot
	{
		FString Root;

		FScopedTempScriptRoot()
			: Root(FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeBind_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)))
		{
			IFileManager::Get().MakeDirectory(*Root, true);
			FFileHelper::SaveStringToFile(TEXT("void __CodeModeSeed() {}\n"), *(Root / TEXT("Seed.as")));
		}

		~FScopedTempScriptRoot()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}

		FAngelscriptEngineStartupRequest MakeRequest(const TCHAR* PkgName) const
		{
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(Root);
			Req.ScriptPackageName = PkgName;
			Req.bEnableModuleCache = false;
			return Req;
		}
	};

	static FString LoadCaseCode(const TCHAR* FileTag, const TCHAR* VersionTag)
	{
		INFO("LoadCaseCode: " << TCHAR_TO_UTF8(FileTag) << " :: " << TCHAR_TO_UTF8(VersionTag));
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}
		const AngelscriptTest::FAngelscriptTestSourceResult Res = Catalog.Get(FileTag, VersionTag);
		REQUIRE(Res.IsSuccess());
		REQUIRE(Res.GetCase() != nullptr);
		const AngelscriptTest::FAngelscriptTestSource Src = Res.GetCase()->GetSource();
		const TConstArrayView<uint8> Bytes = Src.GetBytes();
		const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Conv.Length(), Conv.Get());
	}

	static FString FormatDiagnostics(const FAngelscriptCodeModeResult& Res)
	{
		FString Out = Res.ErrorMessage;
		for (const FAngelscriptCodeModeDiagnostic& D : Res.Diagnostics)
		{
			Out += FString::Printf(TEXT("\n  [%d:%d] %s"), D.UserRow, D.Column, *D.Message);
		}
		return Out;
	}
}

TEST_CASE("AngelscriptBind.CodeMode.StatementsEmitLogsAndHelpers", "[Bindings][CodeMode]")
{
	using namespace CodeModeEvalAndGuardTests_Private;

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT { CVar->Set(PrevEnabled); };

	FScopedTempScriptRoot TempRoot;
	FAngelscriptEngine Engine;
	Engine.Start(TempRoot.MakeRequest(TEXT("/Script/ASCodeModeBind_Emit")));
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	// 1. All 3 StatementsEmitAndLogs cases
	const TCHAR* StatementCases[] = {
		TEXT("emit-structured-and-logs"),
		TEXT("set-result-json-with-containers"),
		TEXT("math-vector-and-map-summary"),
	};
	for (const TCHAR* CaseTag : StatementCases)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/StatementsEmitAndLogs"), CaseTag),
			EAngelscriptCodeModeSourceMode::Statements);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptCodeModeResultCode::Succeeded);
		CHECK_FALSE(Res.ResultPayload.IsEmpty());
		CHECK_FALSE(Res.CapturedLogs.IsEmpty());
	}

	// 2. All 3 FullSourceReturnAndHelpers cases
	const TCHAR* FullSourceCases[] = {
		TEXT("fullsource-string-main-with-helpers"),
		TEXT("fullsource-transform-rotator-color"),
		TEXT("fullsource-void-main-result-json"),
	};
	for (const TCHAR* CaseTag : FullSourceCases)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/FullSourceReturnAndHelpers"), CaseTag),
			EAngelscriptCodeModeSourceMode::FullSource);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK_FALSE(Res.ResultPayload.IsEmpty());
	}

	// 3. All 3 DiagnosticsAndDryRun cases
	{
		// compile-error-row-mapping: deliberate error on user row 4
		FAngelscriptCodeModeRequest ErrReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/DiagnosticsAndDryRun"), TEXT("compile-error-row-mapping")),
			EAngelscriptCodeModeSourceMode::Statements);
		const FAngelscriptCodeModeResult ErrRes = FAngelscriptCodeModeRunner::Execute(Engine, ErrReq);
		CHECK_FALSE(ErrRes.bSucceeded);
		CHECK(ErrRes.ResultCode == EAngelscriptCodeModeResultCode::CompileFailed);
		CHECK_FALSE(ErrRes.Diagnostics.IsEmpty());

		// dry-run-non-execution: bCompileOnly compiles without executing side effects
		FAngelscriptCodeModeRequest DryReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/DiagnosticsAndDryRun"), TEXT("dry-run-non-execution")),
			EAngelscriptCodeModeSourceMode::Statements);
		DryReq.bCompileOnly = true;
		const FAngelscriptCodeModeResult DryRes = FAngelscriptCodeModeRunner::Execute(Engine, DryReq);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(DryRes)));
		REQUIRE(DryRes.bSucceeded);
		CHECK(DryRes.ResultPayload.IsEmpty());
		CHECK(DryRes.CapturedLogs.IsEmpty());
		CHECK(DryRes.ExecutedSteps == 0);

		// runtime-throw-line-mapping: Throw on user row 4
		FAngelscriptCodeModeRequest ThrowReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/DiagnosticsAndDryRun"), TEXT("runtime-throw-line-mapping")),
			EAngelscriptCodeModeSourceMode::Statements);
		const FAngelscriptCodeModeResult ThrowRes = FAngelscriptCodeModeRunner::Execute(Engine, ThrowReq);
		CHECK_FALSE(ThrowRes.bSucceeded);
		CHECK(ThrowRes.ResultCode == EAngelscriptCodeModeResultCode::ExecutionException);
		CHECK(ThrowRes.ExceptionMessage.Contains(TEXT("safety threshold")));
		CHECK(ThrowRes.ExceptionLine >= 1);
	}

	// 4. CVar gate DisabledByCVar
	{
		CVar->Set(0);
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(TEXT("CodeMode::Emit(\"blocked\");"));
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		CHECK_FALSE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptCodeModeResultCode::DisabledByCVar);
		CVar->Set(1);
	}
}

TEST_CASE("AngelscriptBind.CodeMode.GuardsTimeoutEscapeAndSession", "[Bindings][CodeMode]")
{
	using namespace CodeModeEvalAndGuardTests_Private;

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT
	{
		CVar->Set(PrevEnabled);
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FScopedTempScriptRoot TempRoot;
	FAngelscriptEngine Engine;
	Engine.Start(TempRoot.MakeRequest(TEXT("/Script/ASCodeModeBind_Guards")));
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	// 1. All 6 TypeDeclarationGuards cases
	const TCHAR* DeclCases[] = {
		TEXT("reject-uclass-actor-declaration"),
		TEXT("reject-ustruct-declaration"),
		TEXT("reject-uenum-declaration"),
		TEXT("reject-plain-script-class"),
		TEXT("reject-script-interface"),
		TEXT("reject-script-funcdef"),
	};
	for (const TCHAR* CaseTag : DeclCases)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/TypeDeclarationGuards"), CaseTag),
			EAngelscriptCodeModeSourceMode::FullSource);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag));
		CHECK_FALSE(Res.bSucceeded);
		CHECK((Res.ResultCode == EAngelscriptCodeModeResultCode::DisallowedDeclaration
			|| Res.ResultCode == EAngelscriptCodeModeResultCode::CompileFailed
			|| Res.ResultCode == EAngelscriptCodeModeResultCode::PreprocessFailed));
	}

	// 2. Both FuncPtrEscapeGuards cases
	{
		FAngelscriptCodeModeRequest RejectReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/FuncPtrEscapeGuards"), TEXT("reject-local-callback-funcptr")),
			EAngelscriptCodeModeSourceMode::FullSource);
		const FAngelscriptCodeModeResult RejectRes = FAngelscriptCodeModeRunner::Execute(Engine, RejectReq);
		CHECK_FALSE(RejectRes.bSucceeded);
		CHECK((RejectRes.ResultCode == EAngelscriptCodeModeResultCode::DisallowedEscape
			|| RejectRes.ResultCode == EAngelscriptCodeModeResultCode::CompileFailed));

		FAngelscriptCodeModeRequest AllowReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/FuncPtrEscapeGuards"), TEXT("allow-direct-local-helper-call")),
			EAngelscriptCodeModeSourceMode::FullSource);
		const FAngelscriptCodeModeResult AllowRes = FAngelscriptCodeModeRunner::Execute(Engine, AllowReq);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(AllowRes)));
		REQUIRE(AllowRes.bSucceeded);
		CHECK(AllowRes.ResultPayload == TEXT("40"));
	}

	// 3. Both TimeoutAndStepAbort cases + recovery
	{
		FAngelscriptCodeModeRequest LoopReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/TimeoutAndStepAbort"), TEXT("infinite-loop-preserves-partial-logs")),
			EAngelscriptCodeModeSourceMode::Statements);
		LoopReq.TimeoutMs = 200;
		LoopReq.MaxSteps = 5000;
		const FAngelscriptCodeModeResult LoopRes = FAngelscriptCodeModeRunner::Execute(Engine, LoopReq);
		CHECK_FALSE(LoopRes.bSucceeded);
		CHECK(LoopRes.ResultCode == EAngelscriptCodeModeResultCode::TimedOut);
		CHECK_FALSE(LoopRes.CapturedLogs.IsEmpty());

		FAngelscriptCodeModeRequest StepReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/TimeoutAndStepAbort"), TEXT("tight-loop-exceeds-max-steps")),
			EAngelscriptCodeModeSourceMode::Statements);
		StepReq.TimeoutMs = 5000;
		StepReq.MaxSteps = 500;
		const FAngelscriptCodeModeResult StepRes = FAngelscriptCodeModeRunner::Execute(Engine, StepReq);
		CHECK_FALSE(StepRes.bSucceeded);
		CHECK(StepRes.ResultCode == EAngelscriptCodeModeResultCode::TimedOut);

		// Subsequent snippet still executes cleanly
		FAngelscriptCodeModeRequest FollowUp = FAngelscriptCodeModeRequest::ForCodeMode(TEXT("CodeMode::Emit(\"recovered\");"));
		const FAngelscriptCodeModeResult FollowRes = FAngelscriptCodeModeRunner::Execute(Engine, FollowUp);
		REQUIRE(FollowRes.bSucceeded);
		CHECK(FollowRes.ResultPayload == TEXT("recovered"));
	}

	// 4. All 4 SessionScratchpadAndTruncation cases
	{
		const FString SessionId = TEXT("test-session-01");
		FAngelscriptCodeModeRequest WriteReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("session-write-turn")),
			EAngelscriptCodeModeSourceMode::Statements);
		WriteReq.SessionId = SessionId;
		REQUIRE(FAngelscriptCodeModeRunner::Execute(Engine, WriteReq).bSucceeded);

		FAngelscriptCodeModeRequest ReadReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("session-read-and-update-turn")),
			EAngelscriptCodeModeSourceMode::Statements);
		ReadReq.SessionId = SessionId;
		const FAngelscriptCodeModeResult ReadRes = FAngelscriptCodeModeRunner::Execute(Engine, ReadReq);
		REQUIRE(ReadRes.bSucceeded);
		CHECK(ReadRes.ResultPayload.Contains(TEXT("\"hadPriorStage\":true")));

		FAngelscriptCodeModeRequest ClearReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("session-clear-turn")),
			EAngelscriptCodeModeSourceMode::Statements);
		ClearReq.SessionId = SessionId;
		const FAngelscriptCodeModeResult ClearRes = FAngelscriptCodeModeRunner::Execute(Engine, ClearReq);
		REQUIRE(ClearRes.bSucceeded);
		CHECK(ClearRes.ResultPayload.Contains(TEXT("\"cleared\":true")));

		FAngelscriptCodeModeRequest TruncReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("log-and-output-truncation-burst")),
			EAngelscriptCodeModeSourceMode::Statements);
		TruncReq.MaxLogLines = 10;
		TruncReq.MaxOutputChars = 256;
		const FAngelscriptCodeModeResult TruncRes = FAngelscriptCodeModeRunner::Execute(Engine, TruncReq);
		REQUIRE(TruncRes.bSucceeded);
		CHECK(TruncRes.bTruncated);
		CHECK(TruncRes.CapturedLogs.Num() <= 10);
	}

	// 5. FAngelscriptApiSearch progressive discovery
	{
		FAngelscriptApiSearchRequest SearchReq;
		SearchReq.Query = TEXT("Emit");
		SearchReq.Kind = EAngelscriptApiSearchKind::GlobalFunction;
		SearchReq.Limit = 20;
		const FAngelscriptApiSearchResult SearchRes = FAngelscriptApiSearch::Search(Engine, SearchReq);
		CHECK(SearchRes.TotalMatches >= 1);
		CHECK_FALSE(SearchRes.Entries.IsEmpty());
		CHECK_FALSE(FAngelscriptApiSearch::FormatResultText(SearchRes).IsEmpty());
	}
}

TEST_CASE("AngelscriptBind.CodeMode.ContextTelemetryEvidenceAndAsExt", "[Bindings][CodeMode]")
{
	using namespace CodeModeEvalAndGuardTests_Private;

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT
	{
		CVar->Set(PrevEnabled);
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FScopedTempScriptRoot TempRoot;
	const FString ArtifactDir = TempRoot.Root / TEXT("Artifacts");
	const FString LibDir = FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeExtLib_") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
	IFileManager::Get().MakeDirectory(*ArtifactDir, true);
	IFileManager::Get().MakeDirectory(*LibDir, true);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*LibDir, false, true); };
	REQUIRE(FFileHelper::SaveStringToFile(
		TEXT("namespace CodeMode\n{\n\tFString CustomExtHello(FString Name)\n\t{\n\t\treturn \"HelloFromAsExt:\" + Name;\n\t}\n}\n"),
		*(LibDir / TEXT("CodeModeExtTest.as"))));

	FAngelscriptEngine Engine;
	Engine.Start(TempRoot.MakeRequest(TEXT("/Script/ASCodeModeBind_CtxExt")));
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	// 1. LoadLibraryRoot + FAngelscriptApiSearch discovers AS-extended CodeMode::CustomExtHello
	{
		TArray<FString> LoadedMods;
		FString LoadErr;
		REQUIRE(FAngelscriptCodeModeRunner::LoadLibraryRoot(Engine, LibDir, &LoadedMods, &LoadErr));
		CHECK(LoadedMods.Num() >= 1);

		FAngelscriptApiSearchRequest SearchReq;
		SearchReq.Query = TEXT("CustomExtHello");
		SearchReq.Kind = EAngelscriptApiSearchKind::GlobalFunction;
		const FAngelscriptApiSearchResult SearchRes = FAngelscriptApiSearch::Search(Engine, SearchReq);
		CHECK(SearchRes.TotalMatches >= 1);
	}

	// 2. InputJson round-trip, stage timings, Session::* stats, RecordCheck, WriteArtifact, AppendJsonlCheckpoint
	{
		const FString SessionId = TEXT("ctx-session-01");
		const FString Code = TEXT(
			"FString In = CodeMode::GetInputJson();\n"
			"CodeMode::Session::Set(\"k1\", \"v1\");\n"
			"bool bHas = CodeMode::Session::Has(\"k1\");\n"
			"TArray<FString> Keys = CodeMode::Session::ListKeys();\n"
			"float64 Elapsed = CodeMode::GetElapsedMs();\n"
			"CodeMode::RecordCheck(\"input_present\", In.Contains(\"alpha\"), \"{}\");\n"
			"CodeMode::RecordCheck(\"session_key\", bHas && Keys.Num() == 1, \"{}\");\n"
			"bool bWrote = CodeMode::WriteArtifact(\"sub/snap.json\", \"{\\\"ok\\\":true}\");\n"
			"bool bBlocked = !CodeMode::WriteArtifact(\"../escape.txt\", \"nope\");\n"
			"bool bCheckpointed = CodeMode::AppendJsonlCheckpoint(\"shard.jsonl\", \"{\\\"event\\\":\\\"ping\\\"}\");\n"
			"CodeMode::RecordCheck(\"artifact_guards\", bWrote && bBlocked && bCheckpointed, \"{}\");\n"
			"FString Ext = CodeMode::CustomExtHello(\"World\");\n"
			"CodeMode::SetResultJson(Ext + \"|\" + In + \"|\" + (Elapsed >= 0.0 ? \"elapsed_ok\" : \"bad\"));\n");

		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(Code);
		Req.SessionId = SessionId;
		Req.InputJson = TEXT("{\"tag\":\"alpha\"}");
		Req.ArtifactRootDir = ArtifactDir;

		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptCodeModeResultCode::Succeeded);
		CHECK(Res.ResultPayload.Contains(TEXT("HelloFromAsExt:World")));
		CHECK(Res.ResultPayload.Contains(TEXT("alpha")));
		CHECK(Res.TotalMs >= 0.0);
		CHECK(Res.PreprocessMs >= 0.0);
		CHECK(Res.CompileMs >= 0.0);
		CHECK(Res.ExecuteMs >= 0.0);
		CHECK(Res.SessionCallCount == 1);
		CHECK(Res.SessionKeys.Contains(TEXT("k1")));
		CHECK(Res.Checks.Num() == 3);
		CHECK(Res.FailedCheckCount == 0);
		CHECK(Res.LingeringExternalRefCount == 0);
		CHECK(IFileManager::Get().FileExists(*(ArtifactDir / TEXT("sub/snap.json"))));
		CHECK(IFileManager::Get().FileExists(*(ArtifactDir / TEXT("shard.jsonl"))));
		CHECK_FALSE(IFileManager::Get().FileExists(*(TempRoot.Root / TEXT("escape.txt"))));

		// Second call verifies InputJson did NOT leak into Session and SessionCallCount increments
		FAngelscriptCodeModeRequest Req2 = FAngelscriptCodeModeRequest::ForCodeMode(
			TEXT("CodeMode::SetResultJson(CodeMode::GetInputJson() + \"|\" + CodeMode::Session::GetStatsJson());"));
		Req2.SessionId = SessionId;
		const FAngelscriptCodeModeResult Res2 = FAngelscriptCodeModeRunner::Execute(Engine, Req2);
		REQUIRE(Res2.bSucceeded);
		CHECK(Res2.SessionCallCount == 2);
		CHECK_FALSE(Res2.ResultPayload.Contains(TEXT("alpha")));
		CHECK(Res2.ResultPayload.Contains(TEXT("\"callCount\":1")));
	}

	// 3. Assert failure sets AssertionFailed and bSucceeded == false
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			TEXT("CodeMode::Assert(false, \"boom_check\");"));
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		CHECK_FALSE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptCodeModeResultCode::AssertionFailed);
		CHECK(Res.FailedCheckCount == 1);
	}

	// 4. Nested EvalSnippet works at depth 1 and fails closed beyond MaxNestingDepth (2)
	{
		const FString NestedCode = TEXT(
			"FString Child = CodeMode::EvalSnippet(\"void Main() { CodeMode::Emit(\\\"inner_ok\\\"); }\", true, false, \"\", 1000, 10000);\n"
			"CodeMode::SetResultJson(Child);\n");
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(NestedCode);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultPayload.Contains(TEXT("inner_ok")));

		// Depth 3 must fail closed with EngineBusy
		const FString DeepCode = TEXT(
			"FString L1 = \"void Main() { FString L2 = \\\"void Main() { CodeMode::SetResultJson(CodeMode::EvalSnippet(\\\\\\\"void Main() {}\\\\\\\", true, false, \\\\\\\"\\\\\\\", 500, 5000)); }\\\"; CodeMode::SetResultJson(CodeMode::EvalSnippet(L2, true, false, \\\"\\\", 500, 5000)); }\";\n"
			"CodeMode::SetResultJson(CodeMode::EvalSnippet(L1, true, false, \"\", 1000, 10000));\n");
		FAngelscriptCodeModeRequest DeepReq = FAngelscriptCodeModeRequest::ForCodeMode(DeepCode);
		const FAngelscriptCodeModeResult DeepRes = FAngelscriptCodeModeRunner::Execute(Engine, DeepReq);
		REQUIRE(DeepRes.bSucceeded);
		CHECK(DeepRes.ResultPayload.Contains(TEXT("EngineBusy")));
	}
}

TEST_CASE("AngelscriptBind.CodeMode.TransientSnippetFastPath", "[Bindings][CodeMode]")
{
	using namespace CodeModeEvalAndGuardTests_Private;

	struct FSoftReloadWarningSpy final : FOutputDevice
	{
		int32 SoftReloadWarningCount = 0;

		virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			if (V != nullptr && FCString::Strstr(V, TEXT("Performing a Soft Reload during PIE")) != nullptr)
			{
				++SoftReloadWarningCount;
			}
		}
	};

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT
	{
		CVar->Set(PrevEnabled);
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FScopedTempScriptRoot TempRoot;
	const FString LibDir = FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeFastPathLib_") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
	IFileManager::Get().MakeDirectory(*LibDir, true);
	ON_SCOPE_EXIT { IFileManager::Get().DeleteDirectory(*LibDir, false, true); };
	REQUIRE(FFileHelper::SaveStringToFile(
		TEXT("namespace CodeMode\n{\n\tFString FastPathGreet(FString Who)\n\t{\n\t\treturn \"Fast:\" + Who;\n\t}\n}\n"),
		*(LibDir / TEXT("FastPathHelper.as"))));

	FAngelscriptEngine Engine;
	Engine.Start(TempRoot.MakeRequest(TEXT("/Script/ASCodeModeBind_FastPath")));
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	FString LoadErr;
	REQUIRE(FAngelscriptCodeModeRunner::LoadLibraryRoot(Engine, LibDir, nullptr, &LoadErr));

	FSoftReloadWarningSpy WarningSpy;
	if (GLog != nullptr)
	{
		GLog->AddOutputDevice(&WarningSpy);
	}
	ON_SCOPE_EXIT
	{
		if (GLog != nullptr)
		{
			GLog->RemoveOutputDevice(&WarningSpy);
		}
	};

	const FString SnippetCode = TEXT(
		"FString Msg = CodeMode::FastPathGreet(\"Iter\");\n"
		"CodeMode::SetResultJson(Msg);\n");

	// Warm-up call
	{
		FAngelscriptCodeModeRequest WarmReq = FAngelscriptCodeModeRequest::ForCodeMode(SnippetCode);
		const FAngelscriptCodeModeResult WarmRes = FAngelscriptCodeModeRunner::Execute(Engine, WarmReq);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(WarmRes)));
		REQUIRE(WarmRes.bSucceeded);
		CHECK(WarmRes.ResultPayload == TEXT("Fast:Iter"));
		CHECK(WarmRes.LingeringExternalRefCount == 0);
		CHECK(Engine.GetModule(WarmRes.ModuleName) == nullptr);
	}

	// Repeated fast-path calls: verify zero lingering refs, zero PIE soft-reload warnings, and low CompileMs
	constexpr int32 Iterations = 5;
	double TotalCompileMs = 0.0;
	double TotalMs = 0.0;
	for (int32 Index = 0; Index < Iterations; ++Index)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(SnippetCode);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Iteration " << Index << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptCodeModeResultCode::Succeeded);
		CHECK(Res.ResultPayload == TEXT("Fast:Iter"));
		CHECK(Res.LingeringExternalRefCount == 0);
		CHECK(Engine.GetModule(Res.ModuleName) == nullptr);
		TotalCompileMs += Res.CompileMs;
		TotalMs += Res.TotalMs;
	}

	const double AvgCompileMs = TotalCompileMs / static_cast<double>(Iterations);
	const double AvgTotalMs = TotalMs / static_cast<double>(Iterations);
	UE_LOG(
		Angelscript,
		Display,
		TEXT("[CodeModeFastPath] Repeated %d snippets: AvgCompileMs=%.3f AvgTotalMs=%.3f SoftReloadWarnings=%d"),
		Iterations,
		AvgCompileMs,
		AvgTotalMs,
		WarningSpy.SoftReloadWarningCount);

	CHECK(WarningSpy.SoftReloadWarningCount == 0);
	CHECK(AvgCompileMs < 25.0);

	// Compile error through fast path preserves exact UserRow mapping
	{
		const FString BadCode = TEXT(
			"int A = 1;\n"
			"int B = 2;\n"
			"int C = UnknownSymbol_FastPathTest;\n");
		FAngelscriptCodeModeRequest ErrReq = FAngelscriptCodeModeRequest::ForCodeMode(BadCode);
		const FAngelscriptCodeModeResult ErrRes = FAngelscriptCodeModeRunner::Execute(Engine, ErrReq);
		CHECK_FALSE(ErrRes.bSucceeded);
		CHECK(ErrRes.ResultCode == EAngelscriptCodeModeResultCode::CompileFailed);
		REQUIRE_FALSE(ErrRes.Diagnostics.IsEmpty());
		CHECK(ErrRes.Diagnostics[0].UserRow == 3);
		CHECK(ErrRes.LingeringExternalRefCount == 0);
	}
}

TEST_CASE("AngelscriptBind.CodeMode.Runner", "[CodeModeRunner]")
{
	using namespace CodeModeEvalAndGuardTests_Private;

	const FString ScriptPath = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_SCRIPT"));
	if (ScriptPath.IsEmpty())
	{
		return;
	}

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT
	{
		CVar->Set(PrevEnabled);
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FString SourceText;
	REQUIRE(FFileHelper::LoadFileToString(SourceText, *ScriptPath));

	FScopedTempScriptRoot TempRoot;
	FAngelscriptEngine Engine;
	Engine.Start(TempRoot.MakeRequest(TEXT("/Script/ASCodeModeBind_Runner")));
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	const FString LibRoot = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_LIB_ROOT"));
	if (!LibRoot.IsEmpty())
	{
		FString LoadErr;
		const bool bLoaded = FAngelscriptCodeModeRunner::LoadLibraryRoot(Engine, LibRoot, nullptr, &LoadErr);
		INFO("LoadLibraryRoot error: " << TCHAR_TO_UTF8(*LoadErr));
		REQUIRE(bLoaded);
	}

	FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
		SourceText,
		EAngelscriptCodeModeSourceMode::FullSource,
		EAngelscriptCodeModeAccess::ReadOnly);
	Req.Label = FPaths::GetBaseFilename(ScriptPath);
	Req.InputJson = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_INPUT_JSON"));
	Req.ArtifactRootDir = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_ARTIFACT_DIR"));
	Req.TimeoutMs = 0;
	Req.MaxSteps = 0;
	Req.MaxOutputChars = 4 * 1024 * 1024;
	Req.MaxLogLines = 5000;

	const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
	const FString OutputJsonPath = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_OUTPUT_JSON"));
	if (!OutputJsonPath.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputJsonPath), true);
		FFileHelper::SaveStringToFile(
			FAngelscriptCodeModeRunner::ResultToJson(Res),
			*OutputJsonPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
	REQUIRE(Res.bSucceeded);
}

TEST_CASE("AngelscriptBind.CodeMode.SharedReflectionAndReflectionPrimitives", "[Bindings][CodeMode]")
{
	using namespace CodeModeEvalAndGuardTests_Private;

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT
	{
		CVar->Set(PrevEnabled);
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FScopedTempScriptRoot TempRoot;
	FAngelscriptEngine Engine;
	Engine.Start(TempRoot.MakeRequest(TEXT("/Script/ASCodeModeBind_SharedRefl")));
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	// 1. ReadOnly: reflected USTRUCT/UCLASS properties compile & execute, ListPropertyNames/GetPropertyText work, SetPropertyText is rejected.
	{
		const FString ReadOnlyCode = TEXT(
			"FHitResult Hit;\n"
			"Hit.Time = 0.25f;\n"
			"Hit.Distance = 42.5f;\n"
			"AActor Actor = Cast<AActor>(NewObject(GetTransientPackage(), AActor::StaticClass()));\n"
			"CodeMode::Assert(IsValid(Actor), \"actor_valid\");\n"
			"float32 OrigDilation = Actor.CustomTimeDilation;\n"
			"TArray<FString> PropNames = CodeMode::Reflection::ListPropertyNames(Actor);\n"
			"bool bFoundDilation = false;\n"
			"for (int32 i = 0; i < PropNames.Num(); ++i)\n"
			"{\n"
			"    if (PropNames[i] == \"CustomTimeDilation\") { bFoundDilation = true; break; }\n"
			"}\n"
			"FString DilationText = CodeMode::Reflection::GetPropertyText(Actor, \"CustomTimeDilation\");\n"
			"bool bBlockedSet = CodeMode::Reflection::SetPropertyText(Actor, \"CustomTimeDilation\", \"2.5\");\n"
			"CodeMode::Assert(Hit.Time > 0.2f && Hit.Distance > 42.0f, \"struct_refl_ok\");\n"
			"CodeMode::Assert(bFoundDilation, \"list_props_ok\");\n"
			"CodeMode::Assert(DilationText.Contains(\"1\"), \"get_prop_text_ok\");\n"
			"CodeMode::Assert(!bBlockedSet, \"readonly_set_blocked\");\n"
			"CodeMode::Assert(Actor.CustomTimeDilation == OrigDilation, \"readonly_unchanged\");\n"
			"CodeMode::SetResultJson(\"readonly_ok\");\n");

		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			ReadOnlyCode,
			EAngelscriptCodeModeSourceMode::Statements,
			EAngelscriptCodeModeAccess::ReadOnly);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultPayload == TEXT("readonly_ok"));
		CHECK(Res.LingeringExternalRefCount == 0);
	}

	// 2. Mutate: SetPropertyText succeeds and updates the reflected UPROPERTY value.
	{
		const FString MutateCode = TEXT(
			"AActor Actor = Cast<AActor>(NewObject(GetTransientPackage(), AActor::StaticClass()));\n"
			"CodeMode::Assert(IsValid(Actor), \"actor_valid\");\n"
			"bool bSetOk = CodeMode::Reflection::SetPropertyText(Actor, \"CustomTimeDilation\", \"2.5\");\n"
			"FString AfterText = CodeMode::Reflection::GetPropertyText(Actor, \"CustomTimeDilation\");\n"
			"CodeMode::Assert(bSetOk, \"mutate_set_ok\");\n"
			"CodeMode::Assert(Actor.CustomTimeDilation > 2.4f && Actor.CustomTimeDilation < 2.6f, \"direct_prop_updated\");\n"
			"CodeMode::Assert(AfterText.Contains(\"2.5\"), \"text_updated\");\n"
			"CodeMode::SetResultJson(\"mutate_ok\");\n");

		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			MutateCode,
			EAngelscriptCodeModeSourceMode::Statements,
			EAngelscriptCodeModeAccess::Mutate);
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultPayload == TEXT("mutate_ok"));
		CHECK(Res.LingeringExternalRefCount == 0);
	}
}
