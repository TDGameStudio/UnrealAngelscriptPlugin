#include "TestHarness.h"
#include "PreprocessorTestSupport.h"

#include "frontend/Lexer/as_directive_tree.h"

using AngelscriptCoreLexerTest::FPreprocessorRun;
using AngelscriptCoreLexerTest::MakeFlags;

TEST_CASE("AngelscriptCore.Lexer.PreprocessorDirectiveTree.TreePreservesBranchesTerminatorAndExactRanges", "[Lexer][PreprocessorDirectiveTree]")
{
	const FString Source = TEXT("#if FLAG\nint Active;\n#else\nint Inactive;\n#endif\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FLAG"), true}}));
	const AS_NAMESPACE_QUALIFIER asCDirectiveTree& Tree = Run.Result.DirectiveTree;

	REQUIRE(Run.Result.IsValid());
	REQUIRE(Tree.IsStructurallyValid());
	REQUIRE(Tree.GetConditionals().Num() == 1);
	REQUIRE(Tree.GetBranches().Num() == 2);
	REQUIRE(Tree.GetDirectiveRecords().Num() == 3);
	const AS_NAMESPACE_QUALIFIER asSConditionalDirective& Conditional = Tree.GetConditionals()[0];
	CHECK(Conditional.bTerminated);
	CHECK(Conditional.TakenBranchIndex == 0u);
	CHECK(Conditional.BranchIndices.Num() == 2);
	CHECK(Conditional.FullRange.Begin.ByteOffset == 0u);
	CHECK(Conditional.FullRange.End.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("#endif")) + 6));
	CHECK(Tree.GetBranches()[0].BodyRange.Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("\n"))));
	CHECK(Tree.GetBranches()[0].BodyRange.End.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("#else"))));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorDirectiveTree.NoTakenBranchPreservesNormalizedSkippedRanges", "[Lexer][PreprocessorDirectiveTree]")
{
	const FPreprocessorRun Run(
		TEXT("#if FIRST\nint First;\n#elif SECOND\nint Second;\n#endif\n"),
		MakeFlags({{TEXT("FIRST"), false}, {TEXT("SECOND"), false}}));
	const AS_NAMESPACE_QUALIFIER asCDirectiveTree& Tree = Run.Result.DirectiveTree;

	REQUIRE(Run.Result.IsValid());
	CHECK(Tree.GetConditionals()[0].TakenBranchIndex == AS_NAMESPACE_QUALIFIER asSConditionalBranch::InvalidBranchIndex);
	REQUIRE(Tree.GetSkippedRanges().Num() == 2);
	CHECK(Tree.GetSkippedRanges()[0].Range.End.ByteOffset <= Tree.GetSkippedRanges()[1].Range.Begin.ByteOffset);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorDirectiveTree.NestedInactiveTreeRetainsNotEvaluatedChild", "[Lexer][PreprocessorDirectiveTree]")
{
	const FPreprocessorRun Run(
		TEXT("#if OUTER\n#if UNKNOWN\nint Never;\n#endif\n#else\nint Active;\n#endif\n"),
		MakeFlags({{TEXT("OUTER"), false}}));
	const AS_NAMESPACE_QUALIFIER asCDirectiveTree& Tree = Run.Result.DirectiveTree;

	REQUIRE(Run.Result.IsValid());
	REQUIRE(Tree.GetConditionals().Num() == 2);
	CHECK(Tree.GetConditionals()[1].ParentConditionalIndex == 0u);
	CHECK(Tree.GetBranches()[1].Evaluation == AS_NAMESPACE_QUALIFIER asEConditionEvaluation::NotEvaluated);
	REQUIRE(Tree.GetSkippedRanges().Num() == 1);
	CHECK(Tree.GetSkippedRanges()[0].BranchIndex == 0u);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorDirectiveTree.HashInsideStringOrCommentDoesNotCreateDirective", "[Lexer][PreprocessorDirectiveTree]")
{
	const FPreprocessorRun Run(
		TEXT("string Text = \"#if FAKE\";\n// #endif\n#if REAL\nint Value;\n#endif\n"),
		MakeFlags({{TEXT("REAL"), true}}));

	REQUIRE(Run.Result.IsValid());
	CHECK(Run.Result.DirectiveTree.GetConditionals().Num() == 1);
	CHECK(Run.Result.DirectiveTree.GetDirectiveRecords().Num() == 2);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorDirectiveTree.MissingTerminatorRetainsInspectableRecoveryTree", "[Lexer][PreprocessorDirectiveTree]")
{
	const FString Source = TEXT("#if FLAG\nint Value;\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FLAG"), true}}));
	const AS_NAMESPACE_QUALIFIER asCDirectiveTree& Tree = Run.Result.DirectiveTree;

	CHECK_FALSE(Run.Result.IsValid());
	CHECK_FALSE(Tree.IsStructurallyValid());
	REQUIRE(Tree.GetConditionals().Num() == 1);
	CHECK_FALSE(Tree.GetConditionals()[0].bTerminated);
	CHECK(Tree.GetBranches()[0].BodyRange.End.ByteOffset == static_cast<asUINT>(Source.Len()));
	CHECK(Run.DiagnosticRecords.ContainsByPredicate([](const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record)
	{
		return Record.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::MissingEndif);
	}));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorDirectiveTree.DuplicateElseRetainsInvalidRecoveryTree", "[Lexer][PreprocessorDirectiveTree]")
{
	const FPreprocessorRun Run(
		TEXT("#if FLAG\nint A;\n#else\nint B;\n#else\nint C;\n#endif\n"),
		MakeFlags({{TEXT("FLAG"), false}}));

	CHECK_FALSE(Run.Result.IsValid());
	CHECK_FALSE(Run.Result.DirectiveTree.IsStructurallyValid());
	CHECK(Run.Result.DirectiveTree.GetBranches().Num() == 3);
	CHECK(Run.DiagnosticRecords.ContainsByPredicate([](const AS_NAMESPACE_QUALIFIER asSDiagnosticRecord& Record)
	{
		return Record.DiagnosticID == static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEPreprocessorDiagnosticID::DuplicateElse);
	}));
}
