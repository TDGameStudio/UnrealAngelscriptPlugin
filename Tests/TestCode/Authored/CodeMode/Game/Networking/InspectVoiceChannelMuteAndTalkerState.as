/**
 * @version v1
 * @summary Inspect UVoiceChannel active talker packets, remote mute lists, and per-connection voice bandwidth for stuck talkers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-voice-channel-mute-and-talker-state
 */
/**
 * @begin inspect-voice-channel-mute-and-talker-state
 * @summary Query UVoiceChannel and IOnlineVoice talker diagnostics to detect stuck open-mic streams or mute-list synchronization mismatches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for voice channel talker and mute audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("No active UNetDriver found for voice channel diagnostics.");
}

const float32 StuckTalkingSeconds = 120.0f;
TArray<FVoiceTalkerChannelStat> Talkers = NetDebug::GetVoiceChannelTalkerStats(NetDriver);

int32 ActiveTalkerCount = 0;
int32 StuckOpenMicCount = 0;
int32 MuteDesyncCount = 0;
float32 TotalVoiceKBps = 0.0f;
FJsonArray FlaggedTalkers;

for (int32 TIdx = 0; TIdx < Talkers.Num(); ++TIdx)
{
	FVoiceTalkerChannelStat Talker = Talkers[TIdx];
	TotalVoiceKBps += Talker.VoiceBandwidthKBps;

	if (Talker.bIsCurrentlyTalking)
	{
		ActiveTalkerCount += 1;
	}
	bool bStuckMic = Talker.bIsCurrentlyTalking && Talker.ContinuousTalkDurationSeconds >= StuckTalkingSeconds;
	if (bStuckMic)
	{
		StuckOpenMicCount += 1;
	}
	if (Talker.bHasMuteListDesync)
	{
		MuteDesyncCount += 1;
	}

	if (bStuckMic || Talker.bHasMuteListDesync || Talker.DroppedVoicePacketCount > 10)
	{
		FJsonObject Item;
		Item.SetStringField("playerName", Talker.PlayerName);
		Item.SetNumberField("continuousTalkSeconds", Talker.ContinuousTalkDurationSeconds);
		Item.SetNumberField("voiceKBps", Talker.VoiceBandwidthKBps);
		Item.SetNumberField("droppedVoicePackets", Talker.DroppedVoicePacketCount);
		Item.SetBoolField("muteListDesync", Talker.bHasMuteListDesync);
		FlaggedTalkers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("trackedVoiceChannels", Talkers.Num());
Report.SetNumberField("activeTalkerCount", ActiveTalkerCount);
Report.SetNumberField("stuckOpenMicCount", StuckOpenMicCount);
Report.SetNumberField("muteDesyncCount", MuteDesyncCount);
Report.SetNumberField("totalVoiceKBps", TotalVoiceKBps);
Report.SetArrayField("flaggedTalkers", FlaggedTalkers);

UE_LOGFMT(LogAngelscript, Log, "Voice channels: {}/{} talking ({} KB/s), {} stuck mics, {} mute desyncs.", ActiveTalkerCount, Talkers.Num(), TotalVoiceKBps, StuckOpenMicCount, MuteDesyncCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
