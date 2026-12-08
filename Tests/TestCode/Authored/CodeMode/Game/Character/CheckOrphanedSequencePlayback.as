/**
 * @version v1
 * @summary Audits ALevelSequenceActor players in the world for sequences stuck paused at end frame or retaining RestoreState locks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:Sequencer
 * @topic Cap:RuntimeDeepDebug
 *
 * check-orphaned-sequence-playback
 */
/**
 * @begin check-orphaned-sequence-playback
 * @summary Inspects all live ULevelSequencePlayer instances via SequencerDebug to catch paused-at-end cutscenes, leaked camera cuts, or active RestoreState overrides.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for LevelSequencePlayer audit.");
}

TArray<FSequencePlayerRuntimeSnapshot> Players;
SequencerDebug::GetActiveLevelSequencePlayers(World, Players);

FJsonArray FlaggedPlayers;
int32 PlayingCount = 0;

for (int32 i = 0; i < Players.Num(); ++i)
{
	FSequencePlayerRuntimeSnapshot Seq = Players[i];
	if (Seq.bIsPlaying)
	{
		PlayingCount += 1;
	}

	bool bPausedAtEnd = (Seq.bIsPaused && Seq.DurationSec > 0.0f && Seq.CurrentTimeSec >= (Seq.DurationSec - 0.05f));
	bool bStoppedWithActiveCameraCut = (!Seq.bIsPlaying && Seq.bHasActiveCameraCutBinding);
	bool bRestoreStateLeaked = (!Seq.bIsPlaying && Seq.bHasUnrestoredPreAnimatedState);
	bool bStuckZeroPlayRate = (Seq.bIsPlaying && FMath::Abs(Seq.PlayRate) < 0.001f);

	if (bPausedAtEnd || bStoppedWithActiveCameraCut || bRestoreStateLeaked || bStuckZeroPlayRate)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequenceActor", Seq.SequenceActorLabel);
		Entry.SetStringField("sequenceAsset", Seq.SequenceAssetName);
		Entry.SetNumberField("currentTimeSec", Seq.CurrentTimeSec);
		Entry.SetNumberField("durationSec", Seq.DurationSec);
		Entry.SetBoolField("pausedAtEnd", bPausedAtEnd);
		Entry.SetBoolField("stoppedWithCameraCut", bStoppedWithActiveCameraCut);
		Entry.SetBoolField("restoreStateLeaked", bRestoreStateLeaked);
		Entry.SetBoolField("stuckZeroPlayRate", bStuckZeroPlayRate);
		FlaggedPlayers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("sequencePlayersTracked", Players.Num());
Report.SetNumberField("currentlyPlayingCount", PlayingCount);
Report.SetNumberField("flaggedPlayerCount", FlaggedPlayers.Num());
Report.SetArrayField("flaggedPlayers", FlaggedPlayers);

if (FlaggedPlayers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LevelSequencePlayer audit flagged {} orphaned or stuck sequence players out of {}.", FlaggedPlayers.Num(), Players.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "LevelSequencePlayer audit passed across {} sequence players ({} playing).", Players.Num(), PlayingCount);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
