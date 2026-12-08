/**
 * @version v1
 * @summary Detects circular sub-sequence nesting, missing sub-sequence assets, and excessive hierarchy depth across LevelSequences.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * detect-sub-sequence-nesting-cycles-and-depth
 */
/**
 * @begin detect-sub-sequence-nesting-cycles-and-depth
 * @summary Walks UMovieSceneSubTrack and UMovieSceneSubSection references iteratively to catch cycles, broken sub-sequences, and depth above 4.
 * @topic CodeMode
 */
int32 MaxSubSequenceDepth = 4;
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray Issues;
int32 ScannedSequences = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence RootSeq = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (RootSeq == nullptr)
	{
		continue;
	}

	ScannedSequences += 1;
	TArray<ULevelSequence> SeqStack;
	TArray<int32> DepthStack;
	TSet<ULevelSequence> ActivePath;

	SeqStack.Add(RootSeq);
	DepthStack.Add(0);

	int32 MaxDepth = 0;
	int32 NullSubSections = 0;
	bool bCycleFound = false;

	while (SeqStack.Num() > 0)
	{
		int32 Last = SeqStack.Num() - 1;
		ULevelSequence CurSeq = SeqStack[Last];
		int32 CurDepth = DepthStack[Last];
		SeqStack.RemoveAt(Last);
		DepthStack.RemoveAt(Last);

		if (CurDepth > MaxDepth)
		{
			MaxDepth = CurDepth;
		}
		if (CurDepth >= 16)
		{
			continue;
		}

		ActivePath.Add(CurSeq);
		UMovieScene MovieScene = CurSeq.GetMovieScene();
		if (MovieScene == nullptr)
		{
			continue;
		}

		TArray<UMovieSceneTrack> Tracks = MovieScene.GetTracks();
		for (int32 TrackIdx = 0; TrackIdx < Tracks.Num(); ++TrackIdx)
		{
			UMovieSceneSubTrack SubTrack = Cast<UMovieSceneSubTrack>(Tracks[TrackIdx]);
			if (SubTrack == nullptr)
			{
				continue;
			}

			TArray<UMovieSceneSection> Sections = SubTrack.GetAllSections();
			for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
			{
				UMovieSceneSubSection SubSec = Cast<UMovieSceneSubSection>(Sections[SecIdx]);
				if (SubSec == nullptr)
				{
					continue;
				}

				ULevelSequence ChildSeq = Cast<ULevelSequence>(SubSec.GetSequence());
				if (ChildSeq == nullptr)
				{
					NullSubSections += 1;
					continue;
				}

				if (ActivePath.Contains(ChildSeq))
				{
					bCycleFound = true;
					continue;
				}

				SeqStack.Add(ChildSeq);
				DepthStack.Add(CurDepth + 1);
			}
		}
	}

	if (bCycleFound || MaxDepth > MaxSubSequenceDepth || NullSubSections > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("rootSequence", RootSeq.GetPathName());
		Entry.SetNumberField("maxNestingDepth", MaxDepth);
		Entry.SetNumberField("nullSubSections", NullSubSections);
		Entry.SetBoolField("cycleDetected", bCycleFound);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedSequences);
Report.SetNumberField("flaggedSequenceCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited sub-sequence nesting on {} LevelSequences; flagged {} cyclic, deep, or broken hierarchies.", ScannedSequences, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
