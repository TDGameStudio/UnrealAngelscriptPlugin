#include "TestHarness.h"
#include "PreprocessorTestSupport.h"

using AngelscriptCoreLexerTest::FPreprocessorRun;
using AngelscriptCoreLexerTest::MakeFlags;

TEST_CASE("AngelscriptCore.Lexer.PreprocessorPolicy.ValidUsageRestrictionsBecomeTypedRecords", "[Lexer][PreprocessorPolicy]")
{
	const FString Source =
		TEXT("#restrict usage allow Gameplay\n"
			"#restrict usage disallow EditorOnly\n"
			"int Value;\n");
	const FPreprocessorRun Run(Source, {});
	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSRestrictionDirective> Restrictions =
		Run.Result.DirectiveTree.GetRestrictions();

	REQUIRE(Run.Result.IsValid());
	REQUIRE(Restrictions.Num() == 2);
	CHECK(Restrictions[0].Policy == AS_NAMESPACE_QUALIFIER asERestrictionPolicy::Allow);
	CHECK(Restrictions[0].Pattern == FString(TEXT("Gameplay")));
	CHECK(Restrictions[1].Policy == AS_NAMESPACE_QUALIFIER asERestrictionPolicy::Disallow);
	CHECK(Restrictions[1].Pattern == FString(TEXT("EditorOnly")));
	CHECK(Restrictions[0].PatternRange.Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("Gameplay"))));
	CHECK(Run.GetActiveTokenProjection() == FString(TEXT("int|Value|;")));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorPolicy.ActiveNestedRestrictionRetainsBranchOwnership", "[Lexer][PreprocessorPolicy]")
{
	const FPreprocessorRun Run(
		TEXT("#if FEATURE\n#restrict usage allow Runtime\n#endif\n"),
		MakeFlags({{TEXT("FEATURE"), true}}));
	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSRestrictionDirective> Restrictions =
		Run.Result.DirectiveTree.GetRestrictions();

	REQUIRE(Run.Result.IsValid());
	REQUIRE(Restrictions.Num() == 1);
	CHECK(Restrictions[0].BranchIndex == 0u);
	CHECK(Restrictions[0].bActive);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorPolicy.InactiveRestrictionIsPreservedButNotPublishedAsPolicy", "[Lexer][PreprocessorPolicy]")
{
	const FPreprocessorRun Run(
		TEXT("#if FEATURE\n#restrict nonsense maybe too many tokens\n#endif\n"),
		MakeFlags({{TEXT("FEATURE"), false}}));

	REQUIRE(Run.Result.IsValid());
	CHECK(Run.Result.DirectiveTree.GetRestrictions().Num() == 0);
	CHECK(Run.DiagnosticRecords.Num() == 0);
	CHECK(Run.Result.DirectiveTree.GetDirectiveRecords().Num() == 3);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorPolicy.UnknownRestrictionOperationFailsAtOperation", "[Lexer][PreprocessorPolicy]")
{
	const FString Source = TEXT("#restrict access allow Gameplay\n");
	const FPreprocessorRun Run(Source, {});

	CHECK_FALSE(Run.Result.IsValid());
	REQUIRE(Run.DiagnosticRecords.Num() == 1);
	CHECK(Run.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::InvalidRestrictionOperation));
	CHECK(Run.DiagnosticRecords[0].PrimaryRange.Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("access"))));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorPolicy.MissingPolicyAndExtraArgumentFailClosed", "[Lexer][PreprocessorPolicy]")
{
	const FPreprocessorRun MissingPolicy(TEXT("#restrict usage Gameplay\n"), {});
	CHECK_FALSE(MissingPolicy.Result.IsValid());
	REQUIRE(MissingPolicy.DiagnosticRecords.Num() >= 1);
	CHECK(MissingPolicy.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::InvalidRestrictionPolicy));

	const FPreprocessorRun ExtraArgument(TEXT("#restrict usage allow Gameplay Extra\n"), {});
	CHECK_FALSE(ExtraArgument.Result.IsValid());
	REQUIRE(ExtraArgument.DiagnosticRecords.Num() >= 1);
	CHECK(ExtraArgument.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::ExtraRestrictionArgument));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorPolicy.ActiveIncludeIsRejectedWithoutImportGuidance", "[Lexer][PreprocessorPolicy]")
{
	const FPreprocessorRun Run(TEXT("#include \"Other.as\"\nint Value;\n"), {});

	CHECK_FALSE(Run.Result.IsValid());
	CHECK(Run.Result.ActiveTokens.Num() == 0);
	REQUIRE(Run.DiagnosticRecords.Num() == 1);
	CHECK(Run.DiagnosticRecords[0].DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::UnsupportedInclude));
	for (const AS_NAMESPACE_QUALIFIER asSDiagnosticArgument& Argument : Run.DiagnosticRecords[0].Arguments)
	{
		CHECK_FALSE(Argument.ToDisplayString().Contains(TEXT("import"), ESearchCase::IgnoreCase));
	}
	CHECK(Run.Result.DirectiveTree.GetRestrictions().Num() == 0);
}
