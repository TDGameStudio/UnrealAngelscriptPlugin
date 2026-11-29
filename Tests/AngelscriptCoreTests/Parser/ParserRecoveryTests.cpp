#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/Basic/as_diagnostic_renderer.h"
#include "frontend/Parser/as_parser.h"

namespace
{
using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

bool HasErrorAtOffset(const FSessionRun& Run, asUINT ByteOffset)
{
	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
	{
		if (Record.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error
			&& (Record.PrimaryRange.End.ByteOffset == ByteOffset
				|| (Record.PrimaryRange.Begin.ByteOffset <= ByteOffset
					&& ByteOffset < Record.PrimaryRange.End.ByteOffset)))
		{
			return true;
		}
	}
	return false;
}
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.MalformedFKeepsFollowingG", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("int F(){ return 1 } int G(){ return 7; }");
	FSessionRun Run({{TEXT("RecoverFollow.as"), Source}});
	asCParser Parser(Run.Session->GetSema());
	(void)Parser;
	REQUIRE(Run.ResolveDeclarations());
	CHECK(Run.Function(TEXT("G")) != nullptr);
	CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	const int32 One = Source.Find(TEXT("1"));
	REQUIRE(One != INDEX_NONE);
	CHECK(HasErrorAtOffset(Run, static_cast<asUINT>(One + 1)));
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.IncompleteEofIsDistinctFromMidSourceBadToken", "[Parser][ParserRecovery]")
{
	FSessionRun Eof({{TEXT("RecoverEof.as"), TEXT("int G(){ return 7")}});
	asCParser EofParser(Eof.Session->GetSema());
	(void)EofParser;
	const bool bEofClosed = Eof.Session->CloseDeclarationBarrier();
	asCCollectingDiagnosticConsumer EofConsumer;
	Eof.Diagnostics.EmitTo(EofConsumer);

	const FString Mid = TEXT("int F(){ return 1 } int G(){ return 7; }");
	FSessionRun MidRun({{TEXT("RecoverMid.as"), Mid}});
	asCParser MidParser(MidRun.Session->GetSema());
	(void)MidParser;
	REQUIRE(MidRun.ResolveDeclarations());
	CHECK(MidRun.Function(TEXT("G")) != nullptr);
	CHECK_FALSE(MidRun.Session->AnalyzeBodies(1));
	asCCollectingDiagnosticConsumer MidConsumer;
	MidRun.Diagnostics.EmitTo(MidConsumer);
	CHECK(MidConsumer.GetRecords().Num() > 0);
	const bool bEofHasError = EofConsumer.GetRecords().Num() > 0 || !bEofClosed;
	CHECK(bEofHasError);
	if (bEofClosed && EofConsumer.GetRecords().Num() > 0 && MidConsumer.GetRecords().Num() > 0)
	{
		CHECK(EofConsumer.GetRecords()[0].DiagnosticID != MidConsumer.GetRecords()[0].DiagnosticID);
	}
	else
	{
		CHECK_FALSE(bEofClosed);
	}
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.UnexpectedParameterTokenKeepsSpellingLocationAndFollowingDeclaration", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("void Bad(UPARAM(DisplayName=\"Input Value\") int Value) {} int Good(){return 7;}");
	FSessionRun Run({{TEXT("UnexpectedParameterToken.as"), Source}});
	REQUIRE(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	const int32 Unexpected = Source.Find(TEXT("(DisplayName="));
	REQUIRE(Unexpected != INDEX_NONE);
	int32 MatchingErrors = 0;
	for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
	{
		if (Record.DiagnosticID != asDiagnosticIdFromSyntaxReason(TEXT("unexpected-parameter-token")))
		{
			continue;
		}
		++MatchingErrors;
		REQUIRE(Record.Arguments.Num() == 1);
		CHECK(Record.Arguments[0].TextValue == FString(TEXT("(")));
		const auto* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID);
		REQUIRE(Descriptor != nullptr);
		const FString Display = asCDiagnosticRenderer::Render(Descriptor->Format, Record);
		CHECK(Display.Contains(TEXT("Instead found '('")));
		CHECK(Record.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error);
		CHECK(Record.DiagnosticID == asDiagnosticIdFromSyntaxReason(TEXT("unexpected-parameter-token")));
		CHECK(Record.PrimaryRange.Begin.ByteOffset == static_cast<asUINT>(Unexpected));
		CHECK(Record.PrimaryRange.End.ByteOffset == static_cast<asUINT>(Unexpected + 1));
	}
	CHECK(MatchingErrors == 1);
	auto* Unit = Run.Session->GetTranslationUnit();
	REQUIRE(Unit != nullptr);
	CHECK(Unit->Lookup(TEXT("Good")).Num() == 1);
	CHECK(Unit->Lookup(TEXT("Bad")).Num() == 0);
}
