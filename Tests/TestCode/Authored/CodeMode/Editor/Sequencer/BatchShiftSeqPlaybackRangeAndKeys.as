/**
 * @version v1
 * @summary Re-bases LevelSequences starting at negative frames by shifting playback range and all track sections to frame zero.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * batch-shift-level-sequence-playback-range-and-keys
 */
/**
 * @begin batch-shift-level-sequence-playback-range-and-keys
 * @summary Detects negative start frames on /Game/Cinematics/Shots sequences and shifts playback ranges and sections forward to zero.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics/Shots"), Assets, true);

FJsonArray ShiftedSequences;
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

	ScannedSequences += 1;
	TRange<FFrameNumber> PlayRange = MovieScene.GetPlaybackRange();
	int32 StartTick = PlayRange.GetLowerBoundValue().Value;
	int32 EndTick = PlayRange.GetUpperBoundValue().Value;

	if (StartTick >= 0)
	{
		continue;
	}

	int32 DeltaTicks = -StartTick;
	int32 DurationTicks = EndTick - StartTick;
	MovieScene.Modify();
	MovieScene.SetPlaybackRange(FFrameNumber(0), DurationTicks);

	int32 MovedSections = 0;
	TArray<UMovieSceneSection> AllSections = MovieScene.GetAllSections();
	for (int32 SecIdx = 0; SecIdx < AllSections.Num(); ++SecIdx)
	{
		UMovieSceneSection Section = AllSections[SecIdx];
		if (Section == nullptr)
		{
			continue;
		}
		Section.Modify();
		Section.MoveSection(FFrameNumber(DeltaTicks));
		MovedSections += 1;
	}

	ULevelSequenceEditorBlueprintLibrary::RefreshCurrentLevelSequence();

	FJsonObject Entry;
	Entry.SetStringField("sequence", Sequence.GetPathName());
	Entry.SetNumberField("previousStartTick", StartTick);
	Entry.SetNumberField("shiftedDeltaTicks", DeltaTicks);
	Entry.SetNumberField("movedSections", MovedSections);
	ShiftedSequences.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedShotSequences", ScannedSequences);
Report.SetNumberField("rebasedSequenceCount", ShiftedSequences.Num());
Report.SetArrayField("rebasedSequences", ShiftedSequences);

UE_LOGFMT(LogAngelscript, Log, "Re-based {} of {} shot sequences from negative start frames to tick 0.", ShiftedSequences.Num(), ScannedSequences);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
