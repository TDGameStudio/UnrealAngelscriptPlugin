/**
 * @version v1
 * @summary Batch-normalizes generated LevelSequences by tightening playback bounds to CameraCutTrack coverage, enforcing 24fps, and locking evaluation mode.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * batch-normalize-sequence-playback-ranges-and-eval-locks
 */
/**
 * @begin batch-normalize-sequence-playback-ranges-and-eval-locks
 * @summary Scans /Game/Cinematics/Generated LevelSequences to align playback ranges to active camera cuts, set 24fps display rate, and enforce FrameLocked evaluation.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics/Generated"), Assets, true);

int32 ScannedCount = 0;
int32 NormalizedCount = 0;
FJsonArray UpdatedSequences;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence Sequence = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	UMovieScene MovieScene = Sequence.GetMovieScene();
	bool bModified = false;

	FFrameRate TargetDisplayRate(24, 1);
	if (MovieScene.GetDisplayRate() != TargetDisplayRate)
	{
		MovieScene.Modify();
		MovieScene.SetDisplayRate(TargetDisplayRate);
		bModified = true;
	}

	if (MovieScene.GetEvaluationType() != EMovieSceneEvaluationType::FrameLocked)
	{
		if (!bModified)
		{
			MovieScene.Modify();
		}
		MovieScene.SetEvaluationType(EMovieSceneEvaluationType::FrameLocked);
		bModified = true;
	}

	// Tighten playback range to union of camera cut sections when present
	UMovieSceneCameraCutTrack CutTrack = Cast<UMovieSceneCameraCutTrack>(MovieScene.GetCameraCutTrack());
	bool bAdjustedRange = false;
	if (CutTrack != nullptr && CutTrack.GetAllSections().Num() > 0)
	{
		TArray<UMovieSceneSection> CutSections = CutTrack.GetAllSections();
		int32 MinTick = 2147483647;
		int32 MaxTick = -2147483647;

		for (int32 SIdx = 0; SIdx < CutSections.Num(); ++SIdx)
		{
			TRange<FFrameNumber> SecRange = CutSections[SIdx].GetRange();
			MinTick = FMath::Min(MinTick, SecRange.GetLowerBoundValue().GetValue());
			MaxTick = FMath::Max(MaxTick, SecRange.GetUpperBoundValue().GetValue());
		}

		if (MaxTick > MinTick)
		{
			TRange<FFrameNumber> CurrentRange = MovieScene.GetPlaybackRange();
			if (CurrentRange.GetLowerBoundValue().GetValue() != MinTick || CurrentRange.GetUpperBoundValue().GetValue() != MaxTick)
			{
				if (!bModified)
				{
					MovieScene.Modify();
				}
				MovieScene.SetPlaybackRange(FFrameNumber(MinTick), MaxTick - MinTick);
				bAdjustedRange = true;
				bModified = true;
			}
		}
	}

	if (bModified)
	{
		Sequence.MarkPackageDirty();
		NormalizedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("sequencePath", Sequence.GetPathName());
		Entry.SetBoolField("adjustedPlaybackRange", bAdjustedRange);
		Entry.SetStringField("evaluationType", "FrameLocked");
		UpdatedSequences.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("normalizedSequences", NormalizedCount);
Report.SetArrayField("updatedSequences", UpdatedSequences);

UE_LOGFMT(LogAngelscript, Log, "Normalized {} of {} generated LevelSequences (24fps, FrameLocked, cut-aligned bounds).", NormalizedCount, ScannedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
