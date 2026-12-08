/**
 * @version v1
 * @summary Audits dialogue SoundWaves for missing subtitles, empty cue text, and out-of-order or out-of-bounds cue timestamps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AudioPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-dialogue-sound-wave-subtitle-coverage
 */
/**
 * @begin check-dialogue-sound-wave-subtitle-coverage
 * @summary Validates FSubtitleCue arrays on all SoundWaves under /Game/Audio/Dialogue against wave duration and ordering rules.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/Dialogue"), Assets, true);

FJsonArray Issues;
int32 ScannedDialogue = 0;
int32 MissingSubtitlesCount = 0;
int32 TimingErrorCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(Assets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	ScannedDialogue += 1;
	int32 CueCount = Wave.Subtitles.Num();
	if (CueCount == 0)
	{
		MissingSubtitlesCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("asset", Wave.GetPathName());
		Entry.SetStringField("issue", "NoSubtitleCues");
		Entry.SetNumberField("durationSeconds", Wave.Duration);
		Issues.AddObject(Entry);
		continue;
	}

	float PrevTime = -1.0;
	for (int32 CueIdx = 0; CueIdx < CueCount; ++CueIdx)
	{
		FSubtitleCue Cue = Wave.Subtitles[CueIdx];
		FString CueText = Cue.Text.ToString().TrimStartAndEnd();
		bool bEmpty = CueText.IsEmpty();
		bool bNegativeOrUnordered = Cue.Time < 0.0 || Cue.Time < PrevTime;
		bool bPastEnd = Wave.Duration > 0.0 && Cue.Time > Wave.Duration;

		if (bEmpty || bNegativeOrUnordered || bPastEnd)
		{
			TimingErrorCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("asset", Wave.GetPathName());
			Entry.SetNumberField("cueIndex", CueIdx);
			Entry.SetNumberField("cueTime", Cue.Time);
			Entry.SetNumberField("durationSeconds", Wave.Duration);
			Entry.SetBoolField("emptyText", bEmpty);
			Entry.SetBoolField("unorderedTime", bNegativeOrUnordered);
			Entry.SetBoolField("pastDuration", bPastEnd);
			Issues.AddObject(Entry);
		}
		PrevTime = Cue.Time;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDialogueWaves", ScannedDialogue);
Report.SetNumberField("missingSubtitlesCount", MissingSubtitlesCount);
Report.SetNumberField("cueErrorCount", TimingErrorCount);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} dialogue SoundWaves: {} missing subtitles, {} cue defects.", ScannedDialogue, MissingSubtitlesCount, TimingErrorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
