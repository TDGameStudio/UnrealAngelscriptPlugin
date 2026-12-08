/**
 * @version v1
 * @summary Standardizes KeepState completion mode on character animation and transform sections in gameplay transition sequences.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * batch-set-sequencer-keep-state-on-character-tracks
 */
/**
 * @begin batch-set-sequencer-keep-state-on-character-tracks
 * @summary Updates EMovieSceneCompletionMode to KeepState on transform and skeletal animation sections under /Game/Cinematics/Transitions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics/Transitions"), Assets, true);

FJsonArray UpdatedSequences;
int32 ScannedSequences = 0;
int32 TotalUpdatedSections = 0;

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
	int32 UpdatedInSeq = 0;
	TArray<UMovieSceneSection> Sections = MovieScene.GetAllSections();

	for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
	{
		UMovieSceneSection Section = Sections[SecIdx];
		bool bIsCharacterMotion = Cast<UMovieSceneSkeletalAnimationSection>(Section) != nullptr
			|| Cast<UMovieScene3DTransformSection>(Section) != nullptr;
		if (!bIsCharacterMotion)
		{
			continue;
		}

		if (Section.GetCompletionMode() != EMovieSceneCompletionMode::KeepState)
		{
			Section.Modify();
			Section.SetCompletionMode(EMovieSceneCompletionMode::KeepState);
			UpdatedInSeq += 1;
			TotalUpdatedSections += 1;
		}
	}

	if (UpdatedInSeq > 0)
	{
		MovieScene.Modify();
		FJsonObject Entry;
		Entry.SetStringField("sequence", Sequence.GetPathName());
		Entry.SetNumberField("sectionsSetToKeepState", UpdatedInSeq);
		UpdatedSequences.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTransitionSequences", ScannedSequences);
Report.SetNumberField("updatedSequenceCount", UpdatedSequences.Num());
Report.SetNumberField("totalUpdatedSections", TotalUpdatedSections);
Report.SetArrayField("updatedSequences", UpdatedSequences);

UE_LOGFMT(LogAngelscript, Log, "Set KeepState on {} sections across {} of {} transition sequences.", TotalUpdatedSections, UpdatedSequences.Num(), ScannedSequences);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
