#include "TestHarness.h"
#include "PreprocessorTestSupport.h"

using AngelscriptCoreLexerTest::FPreprocessorRun;
using AngelscriptCoreLexerTest::MakeFlags;

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.BooleanConstantsSelectOnlyEligibleBranch", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if 0\nint Never;\n#elif 1\nint Selected;\n"
		"#elif UNKNOWN\nint AlsoNever;\n#else\nint Fallback;\n#endif\n"), {});
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Selected|;")));
	CHECK(Run.DiagnosticRecords.Num() == 0);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.DefinedTestsPresenceNotFlagValue", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if defined(PRESENT) && defined PRESENT && !defined(ABSENT)\n"
		"int Exists;\n#endif\n#if PRESENT\nint Disabled;\n#endif\n"),
		MakeFlags({{TEXT("PRESENT"), false}}));
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Exists|;")));
	CHECK(Run.DiagnosticRecords.Num() == 0);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.ConjunctionBindsTighterThanDisjunction", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if 1 || 0 && 0\nint First;\n#endif\n"
		"#if 0 && 1 || 1\nint Second;\n#endif\n"
		"#if 0 || 1 && 0\nint Wrong;\n#endif\n"), {});
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|First|;|int|Second|;")));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.ParenthesesAndUnaryNegationOverridePrecedence", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if (1 || 0) && 0\nint Wrong;\n#endif\n"
		"#if !!!0 && !!(FEATURE || 0)\nint Selected;\n#endif\n"),
		MakeFlags({{TEXT("FEATURE"), true}}));
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Selected|;")));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.ShortCircuitSuppressesOnlyUnreachableLookups", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if 0 && UNKNOWN\nint Wrong;\n#endif\n"
		"#if 1 || (UNKNOWN && ALSO_UNKNOWN)\nint Selected;\n#endif\n"
		"#if 0\n#if UNKNOWN || (OTHER && 1)\nint Nested;\n#endif\n#endif\n"), {});
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Selected|;")));
	CHECK(Run.DiagnosticRecords.Num() == 0);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.ReachableUnknownOperandReportsItsOriginalRange", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if 0 || UNKNOWN\nint Wrong;\n#endif\n"), {});
	CHECK_FALSE(Run.Result.IsValid());
	CHECK(Run.Result.ActiveTokens.Num() == 0);
	REQUIRE(Run.DiagnosticRecords.Num() == 1);
	const auto& Diagnostic = Run.DiagnosticRecords[0];
	CHECK(Diagnostic.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::UnknownFlag));
	CHECK(Diagnostic.PrimaryRange.Begin.ByteOffset == asUINT(9));
	CHECK(Diagnostic.PrimaryRange.End.ByteOffset == asUINT(16));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.MalformedInactiveOperandsStillFailStructurally", "[Lexer][PreprocessorConditions]")
{
	const TCHAR* Sources[] = {
		TEXT("#if 0 && (\nint Wrong;\n#endif\n"),
		TEXT("#if 1 || defined()\nint Wrong;\n#endif\n"),
		TEXT("#if 0\n#if !\nint Wrong;\n#endif\n#endif\n"),
		TEXT("#if 1\nint First;\n#elif 0 &&\nint Wrong;\n#endif\n")};
	for (const TCHAR* Source : Sources)
	{
		CAPTURE(Source);
		const FPreprocessorRun Run(Source, {});
		CHECK_FALSE(Run.Result.IsValid());
		CHECK(Run.Result.ActiveTokens.Num() == 0);
		REQUIRE(Run.DiagnosticRecords.Num() == 1);
		CHECK(Run.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::MalformedCondition));
	}
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.UnsupportedArithmeticAndMalformedConditionsNeverPublishTokens", "[Lexer][PreprocessorConditions]")
{
	const TCHAR* Conditions[] = {TEXT("2"), TEXT("01"), TEXT("1.0"), TEXT("1 + 0"),
		TEXT("1 & 0"), TEXT("1 == 1"), TEXT("1 ? 1 : 0"), TEXT("(1"), TEXT("1)"),
		TEXT("()"), TEXT("defined(1)"), TEXT("defined A B"), TEXT("1 0"), TEXT("")};
	for (const TCHAR* Condition : Conditions)
	{
		CAPTURE(Condition);
		const FPreprocessorRun Run(FString::Printf(TEXT("#if %s\nint Wrong;\n#endif\n"), Condition), {});
		CHECK_FALSE(Run.Result.IsValid());
		CHECK(Run.Result.ActiveTokens.Num() == 0);
		REQUIRE(Run.DiagnosticRecords.Num() == 1);
		CHECK(Run.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::MalformedCondition));
	}
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.UnexpectedOperatorDiagnosticIdentifiesTheOperator", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if 1 + 0\nint Wrong;\n#endif\n"), {});
	CHECK_FALSE(Run.Result.IsValid());
	REQUIRE(Run.DiagnosticRecords.Num() == 1);
	CHECK(Run.DiagnosticRecords[0].PrimaryRange.Begin.ByteOffset == asUINT(6));
	CHECK(Run.DiagnosticRecords[0].PrimaryRange.End.ByteOffset == asUINT(7));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.SelectedSourceIdentifiersAreNotExpanded", "[Lexer][PreprocessorConditions]")
{
	const FPreprocessorRun Run(TEXT("#if defined(FEATURE) && FEATURE\n"
		"int FEATURE; string defined = \"FEATURE\";\n#endif\n"),
		MakeFlags({{TEXT("FEATURE"), true}}));
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|FEATURE|;|string|defined|=|\"FEATURE\"|;")));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.ExcessiveParenthesisDepthFailsWithoutStackExhaustion", "[Lexer][PreprocessorConditions]")
{
	FString Source(TEXT("#if "));
	for (int32 Index = 0; Index < 512; ++Index) { Source += TEXT("("); }
	Source += TEXT("1");
	for (int32 Index = 0; Index < 512; ++Index) { Source += TEXT(")"); }
	Source += TEXT("\nint Wrong;\n#endif\n");
	const FPreprocessorRun Run(Source, {});
	CHECK_FALSE(Run.Result.IsValid());
	CHECK(Run.Result.ActiveTokens.Num() == 0);
	CHECK(Run.DiagnosticRecords.Num() == 1);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorConditions.LongFlatUnaryAndBooleanChainsDoNotUseRecursiveOperatorParsing", "[Lexer][PreprocessorConditions]")
{
	FString Source(TEXT("#if "));
	for (int32 Index = 0; Index < 2048; ++Index) { Source += TEXT("!"); }
	Source += TEXT("1");
	for (int32 Index = 0; Index < 1024; ++Index) { Source += TEXT(" && 1"); }
	Source += TEXT("\nint Selected;\n#endif\n");
	const FPreprocessorRun Run(Source, {});
	REQUIRE(Run.Result.IsValid());
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Selected|;")));
}
