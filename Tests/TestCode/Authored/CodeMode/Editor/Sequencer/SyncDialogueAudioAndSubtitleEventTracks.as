/**
 * @version v1
 * @summary Populates a LevelSequence audio track with sequential dialogue SoundWaves and creates a synchronized subtitle event track at clip boundaries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * sync-dialogue-audio-and-subtitle-event-tracks
 */
/**
 * @begin sync-dialogue-audio-and-subtitle-event-tracks
 * @summary Appends dialogue USoundWave clips back-to-back on a master UMovieSceneAudioTrack and places matching subtitle trigger keys on a UMovieSceneEventTrack.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro was not found.");
}

TArray<FAssetData> DialogueAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio/Dialogue/IntroScene"), DialogueAssets, false);

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

UMovieSceneAudioTrack AudioTrack = MovieScene.AddTrack<UMovieSceneAudioTrack>();
UMovieSceneEventTrack SubtitleEventTrack = MovieScene.AddTrack<UMovieSceneEventTrack>();
UMovieSceneEventTriggerSection TriggerSection = Cast<UMovieSceneEventTriggerSection>(SubtitleEventTrack.CreateNewSection());
SubtitleEventTrack.AddSection(TriggerSection);

int32 TicksPerSecond = 24000;
int32 CursorTick = 12000; // 0.5s lead-in
int32 GapTicks = 6000;    // 0.25s breath pause between lines
FJsonArray SyncedLines;

for (int32 Index = 0; Index < DialogueAssets.Num(); ++Index)
{
	USoundWave Wave = Cast<USoundWave>(DialogueAssets[Index].GetAsset());
	if (Wave == nullptr)
	{
		continue;
	}

	int32 DurationTicks = FMath::Max(12000, int32(Wave.GetDuration() * float(TicksPerSecond)));
	int32 StartTick = CursorTick;
	int32 EndTick = StartTick + DurationTicks;

	UMovieSceneAudioSection AudioSection = Cast<UMovieSceneAudioSection>(AudioTrack.CreateNewSection());
	AudioSection.SetSound(Wave);
	AudioSection.SetRange(TRange<FFrameNumber>(FFrameNumber(StartTick), FFrameNumber(EndTick)));
	AudioTrack.AddSection(AudioSection);

	FMovieSceneEvent ShowEvent;
	FMovieSceneEvent ClearEvent;
	TriggerSection.EventChannel.GetData().AddKey(FFrameNumber(StartTick), ShowEvent);
	TriggerSection.EventChannel.GetData().AddKey(FFrameNumber(EndTick), ClearEvent);

	FJsonObject LineJson;
	LineJson.SetStringField("soundWave", Wave.GetName());
	LineJson.SetNumberField("startSeconds", double(StartTick) / double(TicksPerSecond));
	LineJson.SetNumberField("endSeconds", double(EndTick) / double(TicksPerSecond));
	SyncedLines.AddObject(LineJson);

	CursorTick = EndTick + GapTicks;
}

MovieScene.SetPlaybackRange(FFrameNumber(0), CursorTick + 12000);
Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("syncedLineCount", SyncedLines.Num());
Report.SetNumberField("totalDurationSeconds", double(CursorTick + 12000) / double(TicksPerSecond));
Report.SetArrayField("dialogueLines", SyncedLines);

UE_LOGFMT(LogAngelscript, Log, "Synchronized {} dialogue audio clips and subtitle event triggers in {}.", SyncedLines.Num(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
