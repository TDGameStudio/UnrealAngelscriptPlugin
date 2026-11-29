#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_builder.h"
#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Lexer/as_tokenizer.h"

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsCore.OwnedNonlocatedGroup", "[Diagnostics][DiagnosticsCore]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	AS_NAMESPACE_QUALIFIER asCSourceFileID ForeignFileID;
	AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(TEXT("A.as"), TEXT("int A;"), &FileID);
	const AS_NAMESPACE_QUALIFIER asCSourceManager Foreign =
		AngelscriptNativeEngineTest::MakeSourceManager(TEXT("A.as"), TEXT("int A;"), &ForeignFileID);

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Engine(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(TEXT("driver"));
	AS_NAMESPACE_QUALIFIER asSDiagnosticGroup Group;
	Group.Primary.DiagnosticID = static_cast<asUINT>(
		AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::InputAdmission);
	Group.Primary.bHasLocation = false;
	Group.Primary.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("empty-source-batch")));
	AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Note;
	Note.DiagnosticID = static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::AttachedNote);
	Note.bHasLocation = false;
	Note.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("prepare sources")));
	Group.Notes.Add(Note);
	AS_NAMESPACE_QUALIFIER asSDiagnosticFixAlternative Fix;
	Fix.Title = TEXT("add-file");
	Group.Fixes.Add(Fix);
	CHECK(Fragment.ReportGroup(Group));

	AS_NAMESPACE_QUALIFIER asSDiagnosticGroup ForeignGroup;
	ForeignGroup.Primary.DiagnosticID = static_cast<asUINT>(
		AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::InvalidUtf8);
	ForeignGroup.Primary.PrimaryRange = Foreign.MakeRange(ForeignFileID, 0, 1);
	CHECK_FALSE(Fragment.ReportGroup(ForeignGroup));
	CHECK(Engine.Submit(MoveTemp(Fragment)));

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Engine.CaptureResult();
	Manager = AS_NAMESPACE_QUALIFIER asCSourceManager();
	REQUIRE((Result->GetGroups().Num()) == (1));
	CHECK_FALSE(Result->GetGroups()[0].Primary.bHasLocation);
	REQUIRE((Result->GetGroups()[0].Notes.Num()) == (1));
	REQUIRE((Result->GetGroups()[0].Fixes.Num()) == (1));
	CHECK((Result->GetGroups()[0].Primary.Arguments[0].TextValue) == (FString(TEXT("empty-source-batch"))));
	CHECK(Result->HasLanguageFailure());
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsCore.DeterministicPolicy", "[Diagnostics][DiagnosticsCore]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileA;
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileB;
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("int A;")));
	Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("B.as"), TEXT("int B;")));
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager(Sources);
	FileA = AS_NAMESPACE_QUALIFIER asCSourceFileID(1);
	FileB = AS_NAMESPACE_QUALIFIER asCSourceFileID(2);

	auto SubmitPair = [&](AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine& Engine, bool bBFirst)
	{
		auto SubmitOne = [&](AS_NAMESPACE_QUALIFIER asCSourceFileID File, FStringView Key, asUINT ID)
		{
			AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(Key);
			Fragment.Diag(Manager.MakeRange(File, 0, 5), ID);
			Engine.Submit(MoveTemp(Fragment));
		};
		if (bBFirst)
		{
			SubmitOne(FileB, TEXT("file-B"), 1004);
			SubmitOne(FileA, TEXT("file-A"), 1001);
		}
		else
		{
			SubmitOne(FileA, TEXT("file-A"), 1001);
			SubmitOne(FileB, TEXT("file-B"), 1004);
		}
	};

	AS_NAMESPACE_QUALIFIER asSDiagnosticOptions Options;
	Options.ErrorReportLimit = 1;
	Options.bSuppressDisplay = true;
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine OrderBA(Manager, Options);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine OrderAB(Manager, Options);
	SubmitPair(OrderBA, true);
	SubmitPair(OrderAB, false);

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> ResultBA =
		OrderBA.CaptureResult();
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> ResultAB =
		OrderAB.CaptureResult();
	REQUIRE((ResultBA->GetGroups().Num()) == (1));
	REQUIRE((ResultAB->GetGroups().Num()) == (1));
	CHECK((ResultBA->GetGroups()[0].Primary.DiagnosticID) == (1001u));
	CHECK((ResultAB->GetGroups()[0].Primary.DiagnosticID) == (1001u));
	REQUIRE((ResultBA->GetVisibleGroups().Num()) == (0));
	CHECK(ResultBA->IsTruncated());
	CHECK(ResultAB->IsTruncated());
	CHECK(ResultBA->HasLanguageFailure());
	CHECK(ResultAB->HasLanguageFailure());

	AS_NAMESPACE_QUALIFIER asSDiagnosticOptions WarnOptions;
	WarnOptions.bWarningsAsErrors = true;
	WarnOptions.PerDiagnosticEnabled.Add(4201, false);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine WarnEngine(Manager, WarnOptions);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment WarnFragment = WarnEngine.CreateFragment(TEXT("warn"));
	AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Warning;
	Warning.DiagnosticID = 4201;
	Warning.Severity = AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning;
	Warning.PrimaryRange = Manager.MakeRange(FileA, 0, 5);
	CHECK(WarnFragment.Report(MoveTemp(Warning)));
	CHECK(WarnEngine.Submit(MoveTemp(WarnFragment)));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> WarnResult =
		WarnEngine.CaptureResult();
	REQUIRE((WarnResult->GetGroups().Num()) == (0));
	CHECK_FALSE(WarnResult->HasLanguageFailure());
	CHECK_FALSE(WarnResult->HasWarningPolicyFailure());
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsCore.HiddenLexicalFailureStillGatesOwnFile", "[Diagnostics][DiagnosticsCore]")
{
	const uint8 Malformed[] = {0xC0, 0xAF};
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	Sources.Add(AngelscriptNativeEngineTest::MakeSharedSourceBytes(
		TEXT("A.as"),
		MakeArrayView(Malformed)));
	Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("B.as"), TEXT("int B;")));
	AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
	Options.StableScope = TEXT("diagnostics.core");
	Options.Diagnostics.bSuppressDisplay = true;
	AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
	CHECK_FALSE(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed));
	REQUIRE((Builder.GetPreprocessedSources().Num()) == (1));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Builder.CaptureDiagnosticResult();
	REQUIRE((Result->GetVisibleGroups().Num()) == (0));
	CHECK(Result->HasLanguageFailure());
	CHECK(Result->GetGroups().Num() >= 1);

	AS_NAMESPACE_QUALIFIER asSBuilderOptions WarnOptions;
	WarnOptions.StableScope = TEXT("diagnostics.core.warn");
	WarnOptions.Diagnostics.bWarningsAsErrors = true;
	WarnOptions.Diagnostics.PerDiagnosticEnabled.Add(4201, false);
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Clean =
		AngelscriptNativeEngineTest::MakeSourceList(TEXT("C.as"), TEXT("int C;"));
	AS_NAMESPACE_QUALIFIER asCBuilder CleanBuilder(Clean, WarnOptions);
	CHECK(CleanBuilder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed));
	CHECK_FALSE(CleanBuilder.CaptureDiagnosticResult()->HasLanguageFailure());
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsCore.AcceptedBoundaries", "[Diagnostics][DiagnosticsCore]")
{
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> Sources;
	Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("A.as"), TEXT("int A;")));
	Sources.Add(AngelscriptNativeEngineTest::MakeSharedSource(TEXT("B.as"), TEXT("int B;")));
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager(Sources);
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileA(1);
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileB(2);

	auto SubmitCross = [&](AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine& Engine, bool bReverse)
	{
		auto Submit = [&](FStringView Key)
		{
			AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(Key);
			AS_NAMESPACE_QUALIFIER asSDiagnosticGroup Group;
			Group.Primary.DiagnosticID = 1001;
			Group.Primary.PrimaryRange = Manager.MakeRange(FileA, 0, 3);
			AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Note;
			Note.DiagnosticID = 6001;
			Note.PrimaryRange = Manager.MakeRange(FileB, 0, 3);
			Group.Notes.Add(Note);
			AS_NAMESPACE_QUALIFIER asSDiagnosticFixAlternative Fix;
			Fix.Title = TEXT("rewrite");
			Fix.Edits.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt::FromText(
				Manager.MakeRange(FileA, 0, 3), TEXT("int")));
			Group.Fixes.Add(Fix);
			Fragment.ReportGroup(MoveTemp(Group));
			Engine.Submit(MoveTemp(Fragment));
		};
		if (bReverse)
		{
			Submit(TEXT("later"));
		}
		else
		{
			Submit(TEXT("earlier"));
		}
	};

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine First(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Second(Manager);
	SubmitCross(First, false);
	SubmitCross(Second, true);
	REQUIRE((First.CaptureResult()->GetGroups().Num()) == (1));
	REQUIRE((Second.CaptureResult()->GetGroups().Num()) == (1));
	REQUIRE((First.CaptureResult()->GetGroups()[0].Notes.Num()) == (1));
	CHECK((First.CaptureResult()->GetGroups()[0].Notes[0].StableSourceKey) == (FString(TEXT("B.as"))));

	for (const int32 Workers : {1, 4})
	{
		AS_NAMESPACE_QUALIFIER asSBuilderOptions Options;
		Options.StableScope = TEXT("diagnostics.core.workers");
		Options.WorkerCount = Workers;
		AS_NAMESPACE_QUALIFIER asCBuilder Builder(Sources, Options);
		CHECK(Builder.RunThrough(AS_NAMESPACE_QUALIFIER asEBuilderStage::Lexed));
		REQUIRE((Builder.GetLexedSources().Num()) == (2));
	}

	AS_NAMESPACE_QUALIFIER asCSourceManager Released =
		AngelscriptNativeEngineTest::MakeSourceManager(TEXT("A.as"), TEXT("int A;"));
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Owned(Released);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Owned.CreateFragment(TEXT("keep"));
	Fragment.Diag(Released.MakeRange(AS_NAMESPACE_QUALIFIER asCSourceFileID(1), 0, 3), 1001)
		<< AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("token"));
	Owned.Submit(MoveTemp(Fragment));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Held =
		Owned.CaptureResult();
	Released = AS_NAMESPACE_QUALIFIER asCSourceManager();
	TConstArrayView<uint8> Bytes;
	CHECK(Held->GetSources().TryGetBytes(
		Held->GetGroups()[0].Primary.PrimaryRange,
		Bytes));
	REQUIRE((Bytes.Num()) == (3));
}
