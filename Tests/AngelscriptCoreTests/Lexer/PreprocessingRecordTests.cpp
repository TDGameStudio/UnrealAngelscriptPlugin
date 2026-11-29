#include "TestHarness.h"
#include "PreprocessorTestSupport.h"

#include "frontend/Lexer/as_preprocessing_record.h"

using AngelscriptCoreLexerTest::FPreprocessorRun;
using AngelscriptCoreLexerTest::MakeFlags;

namespace
{
	const asSPreprocessingRecordEntry* FindRecord(
		TConstArrayView<asSPreprocessingRecordEntry> Records,
		asEPreprocessingRecordKind Kind,
		asUINT EntityIndex)
	{
		for (const asSPreprocessingRecordEntry& Record : Records)
		{
			if (Record.Kind == Kind && Record.EntityIndex == EntityIndex)
			{
				return &Record;
			}
		}
		return nullptr;
	}
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRecord.OverlapAndContainmentReturnConditionalAndDirectiveRecords", "[Lexer][PreprocessorRecord]")
{
	const FString Source =
		TEXT("#if FEATURE\nint Active;\n#else\nint Inactive;\n#endif\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FEATURE"), true}}));
	const asUINT ActiveBegin = static_cast<asUINT>(Source.Find(TEXT("Active")));
	const AS_NAMESPACE_QUALIFIER asCSourceRange ActiveRange = Run.SourceManager.MakeRange(
		Run.FileID, ActiveBegin, ActiveBegin + 6);

	const AS_NAMESPACE_QUALIFIER asSPreprocessingRecordQuery Containing =
		Run.Result.PreprocessingRecord.QueryContaining(ActiveRange);
	CHECK(Containing.Status == asEPreprocessingQueryStatus::Succeeded);
	CHECK(FindRecord(Containing.Records, asEPreprocessingRecordKind::ConditionalBranch, 0) != nullptr);

	const AS_NAMESPACE_QUALIFIER asCSourceRange IfRange = Run.SourceManager.MakeRange(
		Run.FileID, 0, static_cast<asUINT>(Source.Find(TEXT("\n"))));
	const AS_NAMESPACE_QUALIFIER asSPreprocessingRecordQuery Overlapping =
		Run.Result.PreprocessingRecord.QueryOverlapping(IfRange);
	CHECK(Overlapping.Status == asEPreprocessingQueryStatus::Succeeded);
	CHECK(FindRecord(Overlapping.Records, asEPreprocessingRecordKind::Directive, 0) != nullptr);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRecord.QueryResultsRemainInAuthoredSourceOrder", "[Lexer][PreprocessorRecord]")
{
	const FString Source =
		TEXT("#restrict usage allow Runtime\n#if FEATURE\nint Value;\n#endif\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FEATURE"), true}}));
	const AS_NAMESPACE_QUALIFIER asCSourceRange WholeFile = Run.SourceManager.MakeRange(
		Run.FileID, 0, Run.RawTokens.Last().Range.Begin.ByteOffset);
	const AS_NAMESPACE_QUALIFIER asSPreprocessingRecordQuery Query =
		Run.Result.PreprocessingRecord.QueryOverlapping(WholeFile);

	CHECK(Query.Status == asEPreprocessingQueryStatus::Succeeded);
	REQUIRE(Query.Records.Num() >= 4);
	for (int32 Index = 1; Index < Query.Records.Num(); ++Index)
	{
		CHECK(Query.Records[Index - 1].Range.Begin.ByteOffset <= Query.Records[Index].Range.Begin.ByteOffset);
	}
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRecord.DifferentRegionComparisonUsesInnermostBranch", "[Lexer][PreprocessorRecord]")
{
	const FString Source =
		TEXT("#if FEATURE\nint First; int Same;\n#else\nint Other;\n#endif\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FEATURE"), true}}));
	auto WordRange = [&Run, &Source](const TCHAR* Word)
	{
		const asUINT Begin = static_cast<asUINT>(Source.Find(Word));
		return Run.SourceManager.MakeRange(
			Run.FileID, Begin, Begin + static_cast<asUINT>(FCString::Strlen(Word)));
	};

	const AS_NAMESPACE_QUALIFIER asSPreprocessingRegionComparison Same =
		Run.Result.PreprocessingRecord.CompareConditionalRegions(
			WordRange(TEXT("First")), WordRange(TEXT("Same")));
	CHECK(Same.Status == asEPreprocessingQueryStatus::Succeeded);
	CHECK_FALSE(Same.bDifferent);

	const AS_NAMESPACE_QUALIFIER asSPreprocessingRegionComparison Different =
		Run.Result.PreprocessingRecord.CompareConditionalRegions(
			WordRange(TEXT("First")), WordRange(TEXT("Other")));
	CHECK(Different.Status == asEPreprocessingQueryStatus::Succeeded);
	CHECK(Different.bDifferent);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRecord.DirectiveIntersectionDetectsOnlyAuthoredDirectiveRanges", "[Lexer][PreprocessorRecord]")
{
	const FString Source = TEXT("#if FEATURE\nint Value;\n#endif\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FEATURE"), true}}));
	const asUINT ValueBegin = static_cast<asUINT>(Source.Find(TEXT("Value")));
	const AS_NAMESPACE_QUALIFIER asSPreprocessingBoolQuery Body =
		Run.Result.PreprocessingRecord.IntersectsDirective(Run.SourceManager.MakeRange(
			Run.FileID, ValueBegin, ValueBegin + 5));
	CHECK(Body.Status == asEPreprocessingQueryStatus::Succeeded);
	CHECK_FALSE(Body.bValue);

	const AS_NAMESPACE_QUALIFIER asSPreprocessingBoolQuery Boundary =
		Run.Result.PreprocessingRecord.IntersectsDirective(Run.SourceManager.MakeRange(
			Run.FileID, 0, ValueBegin));
	CHECK(Boundary.Status == asEPreprocessingQueryStatus::Succeeded);
	CHECK(Boundary.bValue);
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRecord.SkippedRangesRetainTheirOwningBranchRecord", "[Lexer][PreprocessorRecord]")
{
	const FString Source =
		TEXT("#if FEATURE\nint Active;\n#else\nint Inactive;\n#endif\n");
	const FPreprocessorRun Run(Source, MakeFlags({{TEXT("FEATURE"), true}}));
	const asSPreprocessingRecordEntry* InactiveBranch = FindRecord(
		Run.Result.PreprocessingRecord.GetRecords(),
		asEPreprocessingRecordKind::ConditionalBranch,
		1);
	REQUIRE(InactiveBranch != nullptr);

	const AS_NAMESPACE_QUALIFIER asSSkippedRangeQuery Query =
		Run.Result.PreprocessingRecord.GetSkippedRangesForBranch(InactiveBranch->ID);
	CHECK(Query.Status == asEPreprocessingQueryStatus::Succeeded);
	REQUIRE(Query.Ranges.Num() == 1);
	CHECK(Query.Ranges[0].BranchIndex == 1u);
	CHECK(Query.Ranges[0].Range.Begin.ByteOffset == static_cast<asUINT>(Source.Find(TEXT("\nint Inactive;"))));
}

TEST_CASE("AngelscriptCore.Lexer.PreprocessorRecord.ForeignSnapshotCoordinatesFailDespiteReusedNumericIDs", "[Lexer][PreprocessorRecord]")
{
	const FString Source = TEXT("#if FEATURE\nint Value;\n#endif\n");
	const FPreprocessorRun First(Source, MakeFlags({{TEXT("FEATURE"), false}}));
	const FPreprocessorRun Second(Source, MakeFlags({{TEXT("FEATURE"), false}}));
	const asSPreprocessingRecordEntry* FirstBranch = FindRecord(
		First.Result.PreprocessingRecord.GetRecords(),
		asEPreprocessingRecordKind::ConditionalBranch,
		0);
	const asSPreprocessingRecordEntry* SecondBranch = FindRecord(
		Second.Result.PreprocessingRecord.GetRecords(),
		asEPreprocessingRecordKind::ConditionalBranch,
		0);
	REQUIRE(FirstBranch != nullptr);
	REQUIRE(SecondBranch != nullptr);
	CHECK(FirstBranch->ID.Value == SecondBranch->ID.Value);
	CHECK(FirstBranch->ID.SnapshotID != SecondBranch->ID.SnapshotID);

	const AS_NAMESPACE_QUALIFIER asSPreprocessingRecordQuery ForeignRange =
		Second.Result.PreprocessingRecord.QueryOverlapping(FirstBranch->Range);
	CHECK(ForeignRange.Status == asEPreprocessingQueryStatus::InvalidOwner);
	CHECK(ForeignRange.Records.Num() == 0);

	const AS_NAMESPACE_QUALIFIER asSSkippedRangeQuery ForeignID =
		Second.Result.PreprocessingRecord.GetSkippedRangesForBranch(FirstBranch->ID);
	CHECK(ForeignID.Status == asEPreprocessingQueryStatus::InvalidOwner);
	CHECK(ForeignID.Ranges.Num() == 0);
}
