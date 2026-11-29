#include "TestHarness.h"
#include "PreprocessorTestSupport.h"

using AngelscriptCoreLexerTest::FPreprocessorRun;
using AngelscriptCoreLexerTest::MakeFlags;

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRouting.IfAndSingleNegationRouteActiveTokens", "[Lexer][PreprocessorRouting]")
{
	const FPreprocessorRun Run(
		TEXT("#if FEATURE\nint Enabled;\n#else\nint Disabled;\n#endif\n"
			"#if !EXPERIMENTAL\nbool Stable;\n#endif\n"),
		MakeFlags({{TEXT("FEATURE"), true}, {TEXT("EXPERIMENTAL"), false}}));

	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Enabled|;|bool|Stable|;")));
	CHECK(Run.DiagnosticRecords.Num() == 0);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRouting.IfdefAndIfndefTestFlagPresence", "[Lexer][PreprocessorRouting]")
{
	const FPreprocessorRun Run(
		TEXT("#ifdef PRESENT\nint Present;\n#endif\n"
			"#ifndef ABSENT\nint Absent;\n#endif\n"),
		MakeFlags({{TEXT("PRESENT"), false}}));

	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Present|;|int|Absent|;")));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRouting.ElifSelectsOnlyTheFirstEligibleBranch", "[Lexer][PreprocessorRouting]")
{
	const FPreprocessorRun Run(
		TEXT("#if FIRST\nint First;\n#elif SECOND\nint Second;\n#elif THIRD\nint Third;\n#else\nint Fallback;\n#endif\n"),
		MakeFlags({
			{TEXT("FIRST"), false},
			{TEXT("SECOND"), true},
			{TEXT("THIRD"), true}}));

	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Second|;")));
	REQUIRE(Run.Result.DirectiveTree.GetBranches().Num() == 4);
	CHECK(Run.Result.DirectiveTree.GetBranches()[1].bTaken);
	CHECK(Run.Result.DirectiveTree.GetBranches()[2].Evaluation == AS_NAMESPACE_QUALIFIER asEConditionEvaluation::NotEvaluated);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRouting.NestedInactiveConditionDoesNotEvaluateUnknownFlag", "[Lexer][PreprocessorRouting]")
{
	const FPreprocessorRun Run(
		TEXT("#if OUTER\n#if UNKNOWN\nint Never;\n#endif\n#else\nint Active;\n#endif\n"),
		MakeFlags({{TEXT("OUTER"), false}}));

	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Active|;")));
	CHECK(Run.DiagnosticRecords.Num() == 0);
	CHECK(Run.Result.DirectiveTree.GetBranches().ContainsByPredicate([](const AS_NAMESPACE_QUALIFIER asSConditionalBranch& Branch)
	{
		return Branch.Evaluation == AS_NAMESPACE_QUALIFIER asEConditionEvaluation::NotEvaluated;
	}));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRouting.UnknownEvaluatedFlagFailsClosedWithStableDiagnostic", "[Lexer][PreprocessorRouting]")
{
	const FPreprocessorRun Run(TEXT("#if UNKNOWN\nint Value;\n#endif\n"), {});

	CHECK_FALSE(Run.Result.IsValid());
	CHECK(Run.Result.ActiveTokens.Num() == 0);
	REQUIRE(Run.DiagnosticRecords.Num() == 1);
	CHECK(Run.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::UnknownFlag));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRouting.ElifAfterElseFailsClosed", "[Lexer][PreprocessorRouting]")
{
	const FPreprocessorRun Run(
		TEXT("#if FEATURE\nint A;\n#else\nint B;\n#elif FEATURE\nint C;\n#endif\n"),
		MakeFlags({{TEXT("FEATURE"), true}}));

	CHECK_FALSE(Run.Result.IsValid());
	CHECK(Run.Result.ActiveTokens.Num() == 0);
	CHECK(Run.DiagnosticRecords.ContainsByPredicate([](const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record)
	{
		return Record.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::ElifAfterElse);
	}));
}
