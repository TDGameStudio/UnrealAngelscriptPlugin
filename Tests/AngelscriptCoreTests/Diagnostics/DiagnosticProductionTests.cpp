#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_identifier_table.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Lexer/as_frontend_options.h"
#include "frontend/Lexer/as_preprocessor.h"
#include "frontend/Lexer/as_token.h"
#include "frontend/Lexer/as_tokenizer.h"

#include "Templates/UniquePtr.h"

#include <type_traits>

static_assert(!std::is_copy_constructible_v<AS_NAMESPACE_QUALIFIER asCDiagnostic>);
static_assert(!std::is_copy_assignable_v<AS_NAMESPACE_QUALIFIER asCDiagnostic>);

namespace
{
	class FCountingDiagnosticConsumer final : public AS_NAMESPACE_QUALIFIER asIDiagnosticConsumer
	{
	public:
		void HandleDiagnostics(
			TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> OrderedRecords) override
		{
			++CallCount;
			Records.Reset();
			Records.Append(OrderedRecords.GetData(), OrderedRecords.Num());
		}

		int32 CallCount = 0;
		TArray<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> Records;
	};

	TArray<AS_NAMESPACE_QUALIFIER asCToken> LexAll(AS_NAMESPACE_QUALIFIER asCTokenizer& Tokenizer)
	{
		TArray<AS_NAMESPACE_QUALIFIER asCToken> Tokens;
		for (;;)
		{
			AS_NAMESPACE_QUALIFIER asCToken Token;
			if (!Tokenizer.Lex(Token))
			{
				break;
			}
			Tokens.Add(Token);
			if (Token.Kind == AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile)
			{
				break;
			}
		}
		return Tokens;
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticProduction.TemporaryChainOwnsPayload", "[Diagnostics][DiagnosticProduction]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(
			TEXT("/Angelscript/Game/bad.as"),
			TEXT("bad"),
			&FileID);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment =
		Diagnostics.CreateFragment(TEXT("lexer"));
	const AS_NAMESPACE_QUALIFIER asCSourceRange Primary = Manager.MakeRange(FileID, 0, 3);
	const AS_NAMESPACE_QUALIFIER asCSourceRange Related = Manager.MakeRange(FileID, 1, 2);
	FCountingDiagnosticConsumer Consumer;

	FString TokenText(TEXT("token"));
	AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt Fix =
		AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt::FromText(Primary, TEXT("good"));
	Fragment.Diag(Primary, 1001)
		<< FStringView(TokenText)
		<< int64(-7)
		<< true
		<< AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromUnsigned(9)
		<< Related
		<< Fix;
	TokenText.Reset();
	Fix = AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt();
	CHECK((Consumer.CallCount) == (0));
	CHECK((Diagnostics.GetPendingCount()) == (0u));
	CHECK(Diagnostics.Submit(MoveTemp(Fragment)));
	CHECK((Consumer.CallCount) == (0));
	CHECK((Diagnostics.GetPendingCount()) == (1u));

	Diagnostics.EmitTo(Consumer);
	CHECK((Consumer.CallCount) == (1));
	REQUIRE((Consumer.Records.Num()) == (1));
	const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record = Consumer.Records[0];
	CHECK((Record.DiagnosticID) == (1001u));
	CHECK((Record.PrimaryRange.Begin.ByteOffset) == (0u));
	CHECK((Record.PrimaryRange.End.ByteOffset) == (3u));
	REQUIRE((Record.Arguments.Num()) == (4));
	CHECK((Record.Arguments[0].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Text));
	CHECK((Record.Arguments[0].TextValue) == (FString(TEXT("token"))));
	CHECK((Record.Arguments[1].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Signed));
	CHECK((Record.Arguments[1].SignedValue) == (-7ll));
	CHECK((Record.Arguments[2].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Boolean));
	CHECK(Record.Arguments[2].BooleanValue);
	CHECK((Record.Arguments[3].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Unsigned));
	CHECK((Record.Arguments[3].UnsignedValue) == (9ull));
	REQUIRE((Record.RelatedRanges.Num()) == (1));
	CHECK((Record.RelatedRanges[0].Begin.ByteOffset) == (1u));
	CHECK((Record.RelatedRanges[0].End.ByteOffset) == (2u));
	REQUIRE((Record.FixIts.Num()) == (1));
	const uint8 ExpectedFix[] = {0x67, 0x6F, 0x6F, 0x64};
	REQUIRE((Record.FixIts[0].ReplacementUtf8.Num()) == (UE_ARRAY_COUNT(ExpectedFix)));
	CHECK(FMemory::Memcmp(
		Record.FixIts[0].ReplacementUtf8.GetData(),
		ExpectedFix,
		UE_ARRAY_COUNT(ExpectedFix)) == 0);
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticProduction.SingleReportAndExplicitSubmission", "[Diagnostics][DiagnosticProduction]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(
			TEXT("/Angelscript/Game/owned.as"),
			TEXT("bad"),
			&FileID);
	const AS_NAMESPACE_QUALIFIER asCSourceRange Range = Manager.MakeRange(FileID, 0, 3);

	{
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
		AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment =
			Diagnostics.CreateFragment(TEXT("owned"));
		TUniquePtr<AS_NAMESPACE_QUALIFIER asCDiagnostic> Live =
			MakeUnique<AS_NAMESPACE_QUALIFIER asCDiagnostic>(Fragment.Diag(Range, 1001));
		TUniquePtr<AS_NAMESPACE_QUALIFIER asCDiagnostic> Owner =
			MakeUnique<AS_NAMESPACE_QUALIFIER asCDiagnostic>(MoveTemp(*Live));
		Live.Reset();
		CHECK((Diagnostics.GetPendingCount()) == (0u));
		Owner.Reset();
		CHECK((Diagnostics.GetPendingCount()) == (0u));
		CHECK(Diagnostics.Submit(MoveTemp(Fragment)));
		CHECK((Diagnostics.GetPendingCount()) == (1u));
	}

	{
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
		AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment =
			Diagnostics.CreateFragment(TEXT("nostream"));
		Fragment.Diag(Range, 1001);
		CHECK((Diagnostics.GetPendingCount()) == (0u));
		CHECK(Diagnostics.Submit(MoveTemp(Fragment)));
		CHECK((Diagnostics.GetPendingCount()) == (1u));
	}

	{
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
		{
			AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Abandoned =
				Diagnostics.CreateFragment(TEXT("abandoned"));
			Abandoned.Diag(Range, 1001);
		}
		CHECK((Diagnostics.GetPendingCount()) == (0u));
	}

	{
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
		AS_NAMESPACE_QUALIFIER asCIdentifierTable Identifiers;
		AS_NAMESPACE_QUALIFIER asCTokenizer Tokenizer(
			Manager,
			Manager.MakeRange(FileID, 0, 3),
			AS_NAMESPACE_QUALIFIER asSLexOptions(),
			Identifiers,
			Diagnostics);
		const TArray<AS_NAMESPACE_QUALIFIER asCToken> Tokens = LexAll(Tokenizer);
		CHECK(Tokenizer.FlushDiagnostics());
		const asUINT AfterFlush = Diagnostics.GetPendingCount();
		{
			AS_NAMESPACE_QUALIFIER asCDiagnostic Misuse =
				Tokenizer.Diag(Range, 1001);
			Misuse << FStringView(TEXT("token"));
		}
		CHECK((Diagnostics.GetPendingCount()) == (AfterFlush));
		CHECK_FALSE(Tokenizer.FlushDiagnostics());
		CHECK((Diagnostics.GetPendingCount()) == (AfterFlush));

		asUINT AfterHeldFlush = 0;
		{
			AS_NAMESPACE_QUALIFIER asCTokenizer Second(
				Manager,
				Manager.MakeRange(FileID, 0, 3),
				AS_NAMESPACE_QUALIFIER asSLexOptions(),
				Identifiers,
				Diagnostics);
			AS_NAMESPACE_QUALIFIER asCDiagnostic Held = Second.Diag(Range, 1001);
			CHECK(Second.FlushDiagnostics());
			AfterHeldFlush = Diagnostics.GetPendingCount();
		}
		CHECK((Diagnostics.GetPendingCount()) == (AfterHeldFlush));
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticProduction.LocalErrorSurvivesFlush", "[Diagnostics][DiagnosticProduction]")
{
	const uint8 UnterminatedBytes[] = {0x22, 0x61, 0x62, 0x63};
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SharedSources;
	SharedSources.Add(AngelscriptNativeEngineTest::MakeSharedSourceBytes(
		TEXT("A.as"),
		MakeArrayView(UnterminatedBytes)));
	SharedSources.Add(AngelscriptNativeEngineTest::MakeSharedSource(
		TEXT("B.as"),
		TEXT("int B;")));
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager(SharedSources);
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileA(1);
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileB(2);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
	AS_NAMESPACE_QUALIFIER asCIdentifierTable Identifiers;

	AS_NAMESPACE_QUALIFIER asCTokenizer TokenizerA(
		Manager,
		Manager.MakeRange(FileA, 0, 4),
		AS_NAMESPACE_QUALIFIER asSLexOptions(),
		Identifiers,
		Diagnostics);
	const TArray<AS_NAMESPACE_QUALIFIER asCToken> TokensA = LexAll(TokenizerA);
	REQUIRE((TokensA.Num()) == (2));
	CHECK((TokensA[0].Kind) == (AS_NAMESPACE_QUALIFIER asETokenKind::StringLiteral));
	CHECK(EnumHasAnyFlags(
		TokensA[0].Flags,
		AS_NAMESPACE_QUALIFIER asETokenFlags::Unterminated));
	CHECK((TokensA[0].Range.Begin.ByteOffset) == (0u));
	CHECK((TokensA[0].Range.End.ByteOffset) == (4u));
	CHECK((TokensA[1].Kind) == (AS_NAMESPACE_QUALIFIER asETokenKind::EndOfFile));
	CHECK((TokensA[1].Range.Begin.ByteOffset) == (4u));
	CHECK((TokensA[1].Range.End.ByteOffset) == (4u));
	CHECK(TokenizerA.HasErrors());
	CHECK(TokenizerA.FlushDiagnostics());
	CHECK(TokenizerA.HasErrors());

	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Consumer;
	Diagnostics.EmitTo(Consumer);
	REQUIRE((Consumer.GetRecords().Num()) == (1));
	CHECK((Consumer.GetRecords()[0].DiagnosticID) == (static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asELexDiagnosticID::UnterminatedString)));
	CHECK((Consumer.GetRecords()[0].PrimaryRange.Begin.ByteOffset) == (0u));
	CHECK((Consumer.GetRecords()[0].PrimaryRange.End.ByteOffset) == (4u));

	AS_NAMESPACE_QUALIFIER asCTokenizer TokenizerB(
		Manager,
		Manager.MakeRange(FileB, 0, 6),
		AS_NAMESPACE_QUALIFIER asSLexOptions(),
		Identifiers,
		Diagnostics);
	const TArray<AS_NAMESPACE_QUALIFIER asCToken> TokensB = LexAll(TokenizerB);
	CHECK(TokensB.Num() > 0);
	CHECK_FALSE(TokenizerB.HasErrors());
	CHECK(TokenizerB.FlushDiagnostics());
	CHECK_FALSE(TokenizerB.HasErrors());
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticProduction.PPAndMergeCompatibility", "[Diagnostics][DiagnosticProduction]")
{
	{
		AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
		const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
			AngelscriptNativeEngineTest::MakeSourceManager(
				TEXT("/Angelscript/Game/Include.as"),
				TEXT("#include \"X.as\""),
				&FileID);
		AS_NAMESPACE_QUALIFIER asCIdentifierTable Identifiers;
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
		AS_NAMESPACE_QUALIFIER asCTokenizer Tokenizer(
			Manager,
			Manager.MakeRange(FileID, 0, 15),
			AS_NAMESPACE_QUALIFIER asSLexOptions(
				AS_NAMESPACE_QUALIFIER asEUnicodeIdentifierPolicy::AsciiOnly,
				AS_NAMESPACE_QUALIFIER asETriviaMode::RetainTrivia),
			Identifiers,
			Diagnostics);
		const TArray<AS_NAMESPACE_QUALIFIER asCToken> Tokens = LexAll(Tokenizer);
		Tokenizer.FlushDiagnostics();
		FCountingDiagnosticConsumer Consumer;
		const AS_NAMESPACE_QUALIFIER asCPreprocessorConfiguration Configuration;
		AS_NAMESPACE_QUALIFIER asCPreprocessor Preprocessor(Manager, Configuration, Diagnostics);
		Preprocessor.Process(Tokens);
		CHECK((Consumer.CallCount) == (0));
		Diagnostics.EmitTo(Consumer);
		CHECK((Consumer.CallCount) == (1));
		REQUIRE((Consumer.Records.Num()) == (1));
		CHECK((Consumer.Records[0].DiagnosticID) == (static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::UnsupportedInclude)));
		CHECK((Consumer.Records[0].PrimaryRange.Begin.ByteOffset) == (0u));
		CHECK((Consumer.Records[0].PrimaryRange.End.ByteOffset) == (15u));
	}

	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SharedSources;
	SharedSources.Add(AngelscriptNativeEngineTest::MakeSharedSource(
		TEXT("/Angelscript/Game/A.as"),
		TEXT("aaa")));
	SharedSources.Add(AngelscriptNativeEngineTest::MakeSharedSource(
		TEXT("/Angelscript/Game/B.as"),
		TEXT("bbb")));
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager(SharedSources);
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileA(1);
	const AS_NAMESPACE_QUALIFIER asCSourceFileID FileB(2);

	auto SubmitPair = [&Manager, FileA, FileB](
		AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine& Diagnostics,
		bool bAFirst)
	{
		auto SubmitOne = [&Manager, &Diagnostics](
			AS_NAMESPACE_QUALIFIER asCSourceFileID FileID,
			FStringView FragmentKey,
			asUINT DiagnosticID)
		{
			AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment =
				Diagnostics.CreateFragment(FragmentKey);
			Fragment.Diag(Manager.MakeRange(FileID, 0, 3), DiagnosticID);
			Diagnostics.Submit(MoveTemp(Fragment));
		};
		if (bAFirst)
		{
			SubmitOne(FileA, TEXT("file-A"), 1001);
			SubmitOne(FileB, TEXT("file-B"), 1004);
		}
		else
		{
			SubmitOne(FileB, TEXT("file-B"), 1004);
			SubmitOne(FileA, TEXT("file-A"), 1001);
		}
	};

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine OrderAB(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine OrderBA(Manager);
	SubmitPair(OrderAB, true);
	SubmitPair(OrderBA, false);
	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer ConsumerAB;
	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer ConsumerBA;
	OrderAB.EmitTo(ConsumerAB);
	OrderBA.EmitTo(ConsumerBA);
	REQUIRE((ConsumerAB.GetRecords().Num()) == (2));
	REQUIRE((ConsumerBA.GetRecords().Num()) == (2));
	CHECK((ConsumerAB.GetRecords()[0].DiagnosticID) == (1001u));
	CHECK((ConsumerAB.GetRecords()[1].DiagnosticID) == (1004u));
	CHECK((ConsumerAB.GetRecords()[0].PrimaryRange.Begin.ByteOffset) == (0u));
	CHECK((ConsumerAB.GetRecords()[0].PrimaryRange.End.ByteOffset) == (3u));
	CHECK((ConsumerAB.GetRecords()[1].PrimaryRange.Begin.ByteOffset) == (0u));
	CHECK((ConsumerAB.GetRecords()[1].PrimaryRange.End.ByteOffset) == (3u));
	CHECK((AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::SerializeStable(ConsumerBA.GetRecords())) == (AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::SerializeStable(ConsumerAB.GetRecords())));
}
