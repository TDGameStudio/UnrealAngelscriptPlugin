#include "TestHarness.h"

#include "Core/AngelscriptApiSearch.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSnippet.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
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

	static FString FormatDiagnostics(const FAngelscriptSnippetResult& Res)
	{
		FString Out = Res.ErrorMessage;
		for (const FAngelscriptSnippetDiagnostic& D : Res.Diagnostics)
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
		FAngelscriptSnippetRequest Req = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/StatementsEmitAndLogs"), CaseTag),
			EAngelscriptSnippetSourceMode::Statements);
		const FAngelscriptSnippetResult Res = FAngelscriptSnippetRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptSnippetResultCode::Succeeded);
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
		FAngelscriptSnippetRequest Req = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/FullSourceReturnAndHelpers"), CaseTag),
			EAngelscriptSnippetSourceMode::FullSource);
		const FAngelscriptSnippetResult Res = FAngelscriptSnippetRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK_FALSE(Res.ResultPayload.IsEmpty());
	}

	// 3. All 3 DiagnosticsAndDryRun cases
	{
		// compile-error-row-mapping: deliberate error on user row 4
		FAngelscriptSnippetRequest ErrReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/DiagnosticsAndDryRun"), TEXT("compile-error-row-mapping")),
			EAngelscriptSnippetSourceMode::Statements);
		const FAngelscriptSnippetResult ErrRes = FAngelscriptSnippetRunner::Execute(Engine, ErrReq);
		CHECK_FALSE(ErrRes.bSucceeded);
		CHECK(ErrRes.ResultCode == EAngelscriptSnippetResultCode::CompileFailed);
		CHECK_FALSE(ErrRes.Diagnostics.IsEmpty());

		// dry-run-non-execution: bCompileOnly compiles without executing side effects
		FAngelscriptSnippetRequest DryReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/DiagnosticsAndDryRun"), TEXT("dry-run-non-execution")),
			EAngelscriptSnippetSourceMode::Statements);
		DryReq.bCompileOnly = true;
		const FAngelscriptSnippetResult DryRes = FAngelscriptSnippetRunner::Execute(Engine, DryReq);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(DryRes)));
		REQUIRE(DryRes.bSucceeded);
		CHECK(DryRes.ResultPayload.IsEmpty());
		CHECK(DryRes.CapturedLogs.IsEmpty());
		CHECK(DryRes.ExecutedSteps == 0);

		// runtime-throw-line-mapping: Throw on user row 4
		FAngelscriptSnippetRequest ThrowReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/DiagnosticsAndDryRun"), TEXT("runtime-throw-line-mapping")),
			EAngelscriptSnippetSourceMode::Statements);
		const FAngelscriptSnippetResult ThrowRes = FAngelscriptSnippetRunner::Execute(Engine, ThrowReq);
		CHECK_FALSE(ThrowRes.bSucceeded);
		CHECK(ThrowRes.ResultCode == EAngelscriptSnippetResultCode::ExecutionException);
		CHECK(ThrowRes.ExceptionMessage.Contains(TEXT("safety threshold")));
		CHECK(ThrowRes.ExceptionLine >= 1);
	}

	// 4. CVar gate DisabledByCVar
	{
		CVar->Set(0);
		FAngelscriptSnippetRequest Req = FAngelscriptSnippetRequest::ForCodeMode(TEXT("CodeMode::Emit(\"blocked\");"));
		const FAngelscriptSnippetResult Res = FAngelscriptSnippetRunner::Execute(Engine, Req);
		CHECK_FALSE(Res.bSucceeded);
		CHECK(Res.ResultCode == EAngelscriptSnippetResultCode::DisabledByCVar);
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
		FAngelscriptSnippetRunner::ClearAllSessions();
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
		FAngelscriptSnippetRequest Req = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/TypeDeclarationGuards"), CaseTag),
			EAngelscriptSnippetSourceMode::FullSource);
		const FAngelscriptSnippetResult Res = FAngelscriptSnippetRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag));
		CHECK_FALSE(Res.bSucceeded);
		CHECK((Res.ResultCode == EAngelscriptSnippetResultCode::DisallowedDeclaration
			|| Res.ResultCode == EAngelscriptSnippetResultCode::CompileFailed
			|| Res.ResultCode == EAngelscriptSnippetResultCode::PreprocessFailed));
	}

	// 2. Both FuncPtrEscapeGuards cases
	{
		FAngelscriptSnippetRequest RejectReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/FuncPtrEscapeGuards"), TEXT("reject-local-callback-funcptr")),
			EAngelscriptSnippetSourceMode::FullSource);
		const FAngelscriptSnippetResult RejectRes = FAngelscriptSnippetRunner::Execute(Engine, RejectReq);
		CHECK_FALSE(RejectRes.bSucceeded);
		CHECK((RejectRes.ResultCode == EAngelscriptSnippetResultCode::DisallowedEscape
			|| RejectRes.ResultCode == EAngelscriptSnippetResultCode::CompileFailed));

		FAngelscriptSnippetRequest AllowReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/FuncPtrEscapeGuards"), TEXT("allow-direct-local-helper-call")),
			EAngelscriptSnippetSourceMode::FullSource);
		const FAngelscriptSnippetResult AllowRes = FAngelscriptSnippetRunner::Execute(Engine, AllowReq);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(AllowRes)));
		REQUIRE(AllowRes.bSucceeded);
		CHECK(AllowRes.ResultPayload == TEXT("40"));
	}

	// 3. Both TimeoutAndStepAbort cases + recovery
	{
		FAngelscriptSnippetRequest LoopReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/TimeoutAndStepAbort"), TEXT("infinite-loop-preserves-partial-logs")),
			EAngelscriptSnippetSourceMode::Statements);
		LoopReq.TimeoutMs = 200;
		LoopReq.MaxSteps = 5000;
		const FAngelscriptSnippetResult LoopRes = FAngelscriptSnippetRunner::Execute(Engine, LoopReq);
		CHECK_FALSE(LoopRes.bSucceeded);
		CHECK(LoopRes.ResultCode == EAngelscriptSnippetResultCode::TimedOut);
		CHECK_FALSE(LoopRes.CapturedLogs.IsEmpty());

		FAngelscriptSnippetRequest StepReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/TimeoutAndStepAbort"), TEXT("tight-loop-exceeds-max-steps")),
			EAngelscriptSnippetSourceMode::Statements);
		StepReq.TimeoutMs = 5000;
		StepReq.MaxSteps = 500;
		const FAngelscriptSnippetResult StepRes = FAngelscriptSnippetRunner::Execute(Engine, StepReq);
		CHECK_FALSE(StepRes.bSucceeded);
		CHECK(StepRes.ResultCode == EAngelscriptSnippetResultCode::TimedOut);

		// Subsequent snippet still executes cleanly
		FAngelscriptSnippetRequest FollowUp = FAngelscriptSnippetRequest::ForCodeMode(TEXT("CodeMode::Emit(\"recovered\");"));
		const FAngelscriptSnippetResult FollowRes = FAngelscriptSnippetRunner::Execute(Engine, FollowUp);
		REQUIRE(FollowRes.bSucceeded);
		CHECK(FollowRes.ResultPayload == TEXT("recovered"));
	}

	// 4. All 4 SessionScratchpadAndTruncation cases
	{
		const FString SessionId = TEXT("test-session-01");
		FAngelscriptSnippetRequest WriteReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("session-write-turn")),
			EAngelscriptSnippetSourceMode::Statements);
		WriteReq.SessionId = SessionId;
		REQUIRE(FAngelscriptSnippetRunner::Execute(Engine, WriteReq).bSucceeded);

		FAngelscriptSnippetRequest ReadReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("session-read-and-update-turn")),
			EAngelscriptSnippetSourceMode::Statements);
		ReadReq.SessionId = SessionId;
		const FAngelscriptSnippetResult ReadRes = FAngelscriptSnippetRunner::Execute(Engine, ReadReq);
		REQUIRE(ReadRes.bSucceeded);
		CHECK(ReadRes.ResultPayload.Contains(TEXT("\"hadPriorStage\":true")));

		FAngelscriptSnippetRequest ClearReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("session-clear-turn")),
			EAngelscriptSnippetSourceMode::Statements);
		ClearReq.SessionId = SessionId;
		const FAngelscriptSnippetResult ClearRes = FAngelscriptSnippetRunner::Execute(Engine, ClearReq);
		REQUIRE(ClearRes.bSucceeded);
		CHECK(ClearRes.ResultPayload.Contains(TEXT("\"cleared\":true")));

		FAngelscriptSnippetRequest TruncReq = FAngelscriptSnippetRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/SessionScratchpadAndTruncation"), TEXT("log-and-output-truncation-burst")),
			EAngelscriptSnippetSourceMode::Statements);
		TruncReq.MaxLogLines = 10;
		TruncReq.MaxOutputChars = 256;
		const FAngelscriptSnippetResult TruncRes = FAngelscriptSnippetRunner::Execute(Engine, TruncReq);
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
