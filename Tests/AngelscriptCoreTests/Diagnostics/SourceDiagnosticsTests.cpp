#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_source_location.h"
#include "frontend/Basic/as_source_manager.h"
#include "frontend/Basic/as_source_provenance.h"

#include "Async/ParallelFor.h"

namespace
{
	AS_NAMESPACE_QUALIFIER asCSourceManager MakeManager(
		FStringView LogicalPath,
		FStringView SourceText,
		AS_NAMESPACE_QUALIFIER asCSourceFileID& OutFileID)
	{
		return AngelscriptNativeEngineTest::MakeSourceManager(LogicalPath, SourceText, &OutFileID);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.HalfOpenRangeSelectsExactUtf8Bytes", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Utf8.as"), TEXT("A\u03c0BC"), FileID);
	const AS_NAMESPACE_QUALIFIER asCSourceRange Range = Manager.MakeRange(FileID, 1, 3);
	TConstArrayView<uint8> Slice;
	{
		INFO(TCHAR_TO_UTF8(TEXT("The UTF-8 byte range should resolve.")));
		CHECK(Manager.TryGetBytes(Range, Slice));
	}
	const uint8 Expected[] = {0xCF, 0x80};
	REQUIRE((Slice.Num()) == (2));
	{
		INFO(TCHAR_TO_UTF8(TEXT("[1, 3) should select exactly the two UTF-8 bytes for pi.")));
		CHECK(FMemory::Memcmp(Slice.GetData(), Expected, UE_ARRAY_COUNT(Expected)) == 0);
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.InvalidRangesAreRejected", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Invalid.as"), TEXT("abc"), FileID);
	TConstArrayView<uint8> Slice;
	CHECK_FALSE(Manager.TryGetBytes(Manager.MakeRange(FileID, 2, 1), Slice));
	CHECK_FALSE(Manager.TryGetBytes(Manager.MakeRange(FileID, 0, 4), Slice));
	CHECK_FALSE(Manager.TryGetBytes(AS_NAMESPACE_QUALIFIER asCSourceRange(), Slice));
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.SnapshotIdentityRejectsMixedLocations", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FirstFileID;
	AS_NAMESPACE_QUALIFIER asCSourceFileID SecondFileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager FirstManager =
		MakeManager(TEXT("/Angelscript/Game/Same.as"), TEXT("first"), FirstFileID);
	const AS_NAMESPACE_QUALIFIER asCSourceManager SecondManager =
		MakeManager(TEXT("/Angelscript/Game/Same.as"), TEXT("first"), SecondFileID);
	CHECK((SecondFileID.Value) == (FirstFileID.Value));
	const AS_NAMESPACE_QUALIFIER asCSourceRange Mixed(
		FirstManager.MakeLocation(FirstFileID, 0),
		SecondManager.MakeLocation(SecondFileID, 1));
	TConstArrayView<uint8> Slice;
	CHECK_FALSE(FirstManager.TryGetBytes(Mixed, Slice));
	CHECK_FALSE(SecondManager.TryGetBytes(Mixed, Slice));
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.StableAnchorRelocatesWithoutSnapshotLocalIdentity", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FirstFileID;
	AS_NAMESPACE_QUALIFIER asCSourceFileID SecondFileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager FirstManager =
		MakeManager(TEXT("/Angelscript/Game/Stable.as"), TEXT("value"), FirstFileID);
	const AS_NAMESPACE_QUALIFIER asCSourceManager SecondManager =
		MakeManager(TEXT("/Angelscript/Game/Stable.as"), TEXT("value"), SecondFileID);
	AS_NAMESPACE_QUALIFIER asSStableSourceAnchor Anchor;
	CHECK(FirstManager.TryCreateStableAnchor(
		FirstManager.MakeRange(FirstFileID, 1, 4), Anchor));
	CHECK((Anchor.LogicalSourceKey) == (FString(TEXT("/Angelscript/Game/Stable.as"))));
	{
		INFO(TCHAR_TO_UTF8(TEXT("The anchor should retain durable content identity.")));
		CHECK(Anchor.ContentRevision != 0);
	}

	AS_NAMESPACE_QUALIFIER asCSourceRange Relocated;
	CHECK(SecondManager.TryRelocateStableAnchor(Anchor, Relocated));
	CHECK((Relocated.Begin.ByteOffset) == (1u));
	CHECK((Relocated.End.ByteOffset) == (4u));
	CHECK(Relocated.Begin.SnapshotID != FirstManager.GetSnapshotID());
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.LineMapIsLazyAndUsesUtf8ByteColumns", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Lines.as"), TEXT("one\n\u03c0x\n"), FileID);
	CHECK_FALSE(Manager.HasMaterializedLineMap(FileID));
	AS_NAMESPACE_QUALIFIER asSSourceLineColumn LineColumn;
	CHECK(Manager.TryGetLineColumn(Manager.MakeLocation(FileID, 6), LineColumn));
	CHECK((LineColumn.Line) == (2u));
	CHECK((LineColumn.Column) == (3u));
	CHECK(Manager.HasMaterializedLineMap(FileID));
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.ConcurrentLineQueriesPublishOneEquivalentMap", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Parallel.as"), TEXT("zero\none\ntwo"), FileID);
	TArray<AS_NAMESPACE_QUALIFIER asSSourceLineColumn> Results;
	Results.SetNum(64);

	ParallelFor(Results.Num(), [&Manager, FileID, &Results](int32 Index)
	{
		Manager.TryGetLineColumn(Manager.MakeLocation(FileID, 9), Results[Index]);
	});

	for (const AS_NAMESPACE_QUALIFIER asSSourceLineColumn& Result : Results)
	{
		CHECK((Result.Line) == (3u));
		CHECK((Result.Column) == (1u));
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.OriginQueriesReturnOverlapsAndParentChain", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Origin.as"), TEXT("abcdef"), FileID);

	AS_NAMESPACE_QUALIFIER asSSourceOriginRecord Direct;
	Direct.Kind = AS_NAMESPACE_QUALIFIER asESourceOriginKind::Direct;
	Direct.ProducedRange = Manager.MakeRange(FileID, 0, 6);
	Direct.Producer = TEXT("spelled");
	const AS_NAMESPACE_QUALIFIER asCSourceOriginID DirectID = Manager.AddOrigin(Direct);

	AS_NAMESPACE_QUALIFIER asSSourceOriginRecord Synthetic;
	Synthetic.Kind = AS_NAMESPACE_QUALIFIER asESourceOriginKind::Synthetic;
	Synthetic.ProducedRange = Manager.MakeRange(FileID, 2, 4);
	Synthetic.ParentRange = Manager.MakeRange(FileID, 1, 3);
	Synthetic.ParentOrigin = DirectID;
	Synthetic.Producer = TEXT("test-transform");
	const AS_NAMESPACE_QUALIFIER asCSourceOriginID SyntheticID = Manager.AddOrigin(Synthetic);
	CHECK(DirectID.IsValid());
	CHECK(SyntheticID.IsValid());
	TArray<AS_NAMESPACE_QUALIFIER asSSourceOriginRecord> Overlaps;
	CHECK(Manager.FindOrigins(Manager.MakeRange(FileID, 2, 3), Overlaps));
	REQUIRE((Overlaps.Num()) == (2));
	CHECK((Overlaps[0].Kind) == (AS_NAMESPACE_QUALIFIER asESourceOriginKind::Direct));
	CHECK((Overlaps[1].Kind) == (AS_NAMESPACE_QUALIFIER asESourceOriginKind::Synthetic));

	TArray<AS_NAMESPACE_QUALIFIER asSSourceOriginRecord> Chain;
	CHECK(Manager.TryResolveOriginChain(SyntheticID, Chain));
	REQUIRE((Chain.Num()) == (2));
	CHECK((Chain[0].Producer) == (FString(TEXT("test-transform"))));
	CHECK((Chain[1].Producer) == (FString(TEXT("spelled"))));

	AS_NAMESPACE_QUALIFIER asCSourceFileID OtherFileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager OtherManager =
		MakeManager(TEXT("/Angelscript/Game/Origin.as"), TEXT("abcdef"), OtherFileID);
	CHECK_FALSE(OtherManager.TryResolveOriginChain(SyntheticID, Chain));
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.StableAnchorRevisionMismatchFailsRelocation", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID OriginalFileID;
	AS_NAMESPACE_QUALIFIER asCSourceFileID ChangedFileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager OriginalManager =
		MakeManager(TEXT("/Angelscript/Game/Revision.as"), TEXT("before"), OriginalFileID);
	const AS_NAMESPACE_QUALIFIER asCSourceManager ChangedManager =
		MakeManager(TEXT("/Angelscript/Game/Revision.as"), TEXT("after"), ChangedFileID);
	AS_NAMESPACE_QUALIFIER asSStableSourceAnchor Anchor;
	CHECK(OriginalManager.TryCreateStableAnchor(
		OriginalManager.MakeRange(OriginalFileID, 0, 6), Anchor));
	AS_NAMESPACE_QUALIFIER asCSourceRange Relocated;
	CHECK_FALSE(ChangedManager.TryRelocateStableAnchor(Anchor, Relocated));
	CHECK_FALSE(Relocated.Begin.IsValid());
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.StructuredDiagnosticsDeferRenderingAndKeepTypedArguments", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Diagnostic.as"), TEXT("bad value"), FileID);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Diagnostics.CreateFragment(TEXT("parser/body-0"));

	AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Record;
	Record.DiagnosticID = 4101;
	Record.Severity = AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error;
	Record.PrimaryRange = Manager.MakeRange(FileID, 0, 3);
	Record.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("value")));
	Record.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromSigned(42));
	Record.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromBoolean(true));
	CHECK(Fragment.Report(MoveTemp(Record)));
	CHECK(Diagnostics.Submit(MoveTemp(Fragment)));

	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Consumer;
	Diagnostics.EmitTo(Consumer);
	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSDiagnosticRecord> Records = Consumer.GetRecords();
	REQUIRE((Records.Num()) == (1));
	CHECK((Records[0].DiagnosticID) == (4101u));
	CHECK((Records[0].Severity) == (AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error));
	CHECK((Records[0].Arguments[0].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Text));
	CHECK((Records[0].Arguments[1].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Signed));
	CHECK((Records[0].Arguments[1].SignedValue) == (42ll));
	CHECK((Records[0].Arguments[2].Kind) == (AS_NAMESPACE_QUALIFIER asEDiagnosticArgumentKind::Boolean));

	const FString Rendered = AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::Render(
		TEXT("unexpected {0} {1} enabled={2}"), Records[0]);
	CHECK((Rendered) == (FString(TEXT("unexpected value 42 enabled=true"))));
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.RelatedRangesAndFixItsRemainSourceBound", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	AS_NAMESPACE_QUALIFIER asCSourceFileID ForeignFileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Fix.as"), TEXT("old name"), FileID);
	const AS_NAMESPACE_QUALIFIER asCSourceManager ForeignManager =
		MakeManager(TEXT("/Angelscript/Game/Fix.as"), TEXT("old name"), ForeignFileID);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics(Manager);

	AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Valid;
	Valid.DiagnosticID = 4201;
	Valid.Severity = AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning;
	Valid.PrimaryRange = Manager.MakeRange(FileID, 0, 3);
	Valid.RelatedRanges.Add(Manager.MakeRange(FileID, 4, 8));
	Valid.FixIts.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticFixIt::FromText(
		Manager.MakeRange(FileID, 0, 3), TEXT("new")));
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment ValidFragment = Diagnostics.CreateFragment(TEXT("sema/name"));
	CHECK(ValidFragment.Report(MoveTemp(Valid)));
	CHECK(Diagnostics.Submit(MoveTemp(ValidFragment)));

	AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Invalid;
	Invalid.DiagnosticID = 4202;
	Invalid.Severity = AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error;
	Invalid.PrimaryRange = Manager.MakeRange(FileID, 0, 3);
	Invalid.RelatedRanges.Add(ForeignManager.MakeRange(ForeignFileID, 0, 3));
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment InvalidFragment = Diagnostics.CreateFragment(TEXT("sema/foreign"));
	CHECK_FALSE(InvalidFragment.Report(MoveTemp(Invalid)));

	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer Consumer;
	Diagnostics.EmitTo(Consumer);
	REQUIRE((Consumer.GetRecords().Num()) == (1));
	REQUIRE((Consumer.GetRecords()[0].RelatedRanges.Num()) == (1));
	REQUIRE((Consumer.GetRecords()[0].FixIts.Num()) == (1));
	const uint8 Expected[] = {'n', 'e', 'w'};
	CHECK(FMemory::Memcmp(
		Consumer.GetRecords()[0].FixIts[0].ReplacementUtf8.GetData(),
		Expected,
		UE_ARRAY_COUNT(Expected)) == 0);
}

TEST_CASE("AngelscriptCore.Diagnostics.SourceDiagnostics.ParallelFragmentMergeMatchesSingleThreadOrder", "[Diagnostics][SourceDiagnostics]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		MakeManager(TEXT("/Angelscript/Game/Ordering.as"), TEXT("abcdefgh"), FileID);
	auto Populate = [&Manager, FileID](AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine& Diagnostics, bool bParallel)
	{
		auto SubmitFragment = [&Manager, FileID, &Diagnostics](int32 FragmentIndex)
		{
			const FString FragmentKey = FString::Printf(TEXT("fragment-%d"), FragmentIndex);
			AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Diagnostics.CreateFragment(FragmentKey);
			for (int32 LocalIndex = 0; LocalIndex < 2; ++LocalIndex)
			{
				AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Record;
				Record.DiagnosticID = 4300 + static_cast<asUINT>(FragmentIndex);
				Record.Severity = FragmentIndex == 0
					? AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Warning
					: AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error;
				Record.PrimaryRange = Manager.MakeRange(FileID, 2, 4);
				Record.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromSigned(LocalIndex));
				Fragment.Report(MoveTemp(Record));
			}
			Diagnostics.Submit(MoveTemp(Fragment));
		};

		if (bParallel)
		{
			ParallelFor(2, SubmitFragment);
		}
		else
		{
			SubmitFragment(0);
			SubmitFragment(1);
		}
	};

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine SingleThreaded(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine MultiThreaded(Manager);
	Populate(SingleThreaded, false);
	Populate(MultiThreaded, true);
	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer SingleConsumer;
	AS_NAMESPACE_QUALIFIER asCCollectingDiagnosticConsumer MultiConsumer;
	SingleThreaded.EmitTo(SingleConsumer);
	MultiThreaded.EmitTo(MultiConsumer);

	CHECK((AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::SerializeStable(MultiConsumer.GetRecords())) == (AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer::SerializeStable(SingleConsumer.GetRecords())));
	REQUIRE((SingleConsumer.GetRecords().Num()) == (4));
	CHECK((SingleConsumer.GetRecords()[0].DiagnosticID) == (4301u));
	CHECK((SingleConsumer.GetRecords()[0].Arguments[0].SignedValue) == (0ll));
	CHECK((SingleConsumer.GetRecords()[1].Arguments[0].SignedValue) == (1ll));
}
