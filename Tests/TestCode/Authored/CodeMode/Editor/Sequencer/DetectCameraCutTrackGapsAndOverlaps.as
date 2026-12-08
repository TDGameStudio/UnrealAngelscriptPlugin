/**
 * @version v1
 * @summary Detects playback range gaps, overlapping camera cuts, and unbound camera bindings on LevelSequence CameraCutTracks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * detect-camera-cut-track-gaps-and-overlaps
 */
/**
 * @begin detect-camera-cut-track-gaps-and-overlaps
 * @summary Inspects UMovieSceneCameraCutTrack sections in each LevelSequence to flag black-frame gaps, overlaps, and invalid camera IDs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray SequenceFindings;
int32 ScannedSequences = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence Sequence = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (Sequence == nullptr)
	{
		continue;
	}

	UMovieScene MovieScene = Sequence.GetMovieScene();
	if (MovieScene == nullptr)
	{
		continue;
	}

	UMovieSceneCameraCutTrack CameraCutTrack = Cast<UMovieSceneCameraCutTrack>(MovieScene.GetCameraCutTrack());
	if (CameraCutTrack == nullptr)
	{
		continue;
	}

	ScannedSequences += 1;
	TRange<FFrameNumber> PlaybackRange = MovieScene.GetPlaybackRange();
	int32 PlayStart = PlaybackRange.GetLowerBoundValue().Value;
	int32 PlayEnd = PlaybackRange.GetUpperBoundValue().Value;

	TArray<int32> SectionStarts;
	TArray<int32> SectionEnds;
	int32 UnboundCameraSections = 0;

	TArray<UMovieSceneSection> Sections = CameraCutTrack.GetAllSections();
	for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
	{
		UMovieSceneCameraCutSection CutSec = Cast<UMovieSceneCameraCutSection>(Sections[SecIdx]);
		if (CutSec == nullptr || !CutSec.IsActive())
		{
			continue;
		}

		if (!CutSec.GetCameraBindingID().IsValid())
		{
			UnboundCameraSections += 1;
		}

		TRange<FFrameNumber> SecRange = CutSec.GetRange();
		int32 StartTick = SecRange.HasLowerBound() ? SecRange.GetLowerBoundValue().Value : PlayStart;
		int32 EndTick = SecRange.HasUpperBound() ? SecRange.GetUpperBoundValue().Value : PlayEnd;
		SectionStarts.Add(StartTick);
		SectionEnds.Add(EndTick);
	}

	// Insertion sort parallel start/end arrays by start tick.
	for (int32 i = 1; i < SectionStarts.Num(); ++i)
	{
		int32 KeyStart = SectionStarts[i];
		int32 KeyEnd = SectionEnds[i];
		int32 j = i - 1;
		while (j >= 0 && SectionStarts[j] > KeyStart)
		{
			SectionStarts[j + 1] = SectionStarts[j];
			SectionEnds[j + 1] = SectionEnds[j];
			j -= 1;
		}
		SectionStarts[j + 1] = KeyStart;
		SectionEnds[j + 1] = KeyEnd;
	}

	int32 GapCount = 0;
	int32 OverlapCount = 0;
	if (SectionStarts.Num() > 0 && SectionStarts[0] > PlayStart)
	{
		GapCount += 1;
	}

	for (int32 i = 1; i < SectionStarts.Num(); ++i)
	{
		if (SectionStarts[i] > SectionEnds[i - 1])
		{
			GapCount += 1;
		}
		else if (SectionStarts[i] < SectionEnds[i - 1])
		{
			OverlapCount += 1;
		}
	}

	if (SectionEnds.Num() > 0 && SectionEnds[SectionEnds.Num() - 1] < PlayEnd)
	{
		GapCount += 1;
	}

	if (GapCount > 0 || OverlapCount > 0 || UnboundCameraSections > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Sequence.GetPathName());
		Entry.SetNumberField("cameraCutSections", SectionStarts.Num());
		Entry.SetNumberField("gapCount", GapCount);
		Entry.SetNumberField("overlapCount", OverlapCount);
		Entry.SetNumberField("unboundCameraSections", UnboundCameraSections);
		SequenceFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCameraCutSequences", ScannedSequences);
Report.SetNumberField("sequencesWithIssues", SequenceFindings.Num());
Report.SetArrayField("findings", SequenceFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited CameraCutTracks on {} LevelSequences; flagged {} with gaps, overlaps, or unbound cameras.", ScannedSequences, SequenceFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
