/**
 * @version v1
 * @summary Audits LevelSequence EvaluationType and ClockSource to keep dialogue shots audio-locked and master cuts frame-locked.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-seq-evaluation-type-and-clock-source
 */
/**
 * @begin check-seq-evaluation-type-and-clock-source
 * @summary Checks UMovieScene EvaluationType and ClockSource across /Game/Cinematics against dialogue lip-sync and master cutscene rules.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray Mismatches;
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
	FString SeqPath = Sequence.GetPathName();
	EMovieSceneEvaluationType EvalType = MovieScene.GetEvaluationType();
	EUpdateClockSource ClockSource = MovieScene.GetClockSource();

	bool bIsDialogueShot = SeqPath.Contains("/Dialogue/") || SeqPath.Contains("_Dialog");
	bool bIsMasterCut = SeqPath.Contains("/Masters/") || SeqPath.Contains("Master_");

	bool bDialogueNeedsAudioClock = bIsDialogueShot && ClockSource != EUpdateClockSource::Audio;
	bool bMasterNeedsFrameLocked = bIsMasterCut && EvalType != EMovieSceneEvaluationType::FrameLocked;

	if (bDialogueNeedsAudioClock || bMasterNeedsFrameLocked)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", SeqPath);
		Entry.SetStringField("evaluationType", FString::Format("{}", EvalType));
		Entry.SetStringField("clockSource", FString::Format("{}", ClockSource));
		Entry.SetBoolField("dialogueNotAudioClocked", bDialogueNeedsAudioClock);
		Entry.SetBoolField("masterNotFrameLocked", bMasterNeedsFrameLocked);
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedSequences);
Report.SetNumberField("policyMismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Audited evaluation type and clock source across {} LevelSequences; found {} mismatches.", ScannedSequences, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
