/**
 * @version v1
 * @summary Inspect Iris UDataStreamManager send windows, in-flight packet records, and resend ratios per connection.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-data-stream-send-window-health
 */
/**
 * @begin inspect-iris-data-stream-send-window-health
 * @summary Query Iris ReplicationDataStream and NetTokenDataStream ack window fill ratios and packet resend counters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris DataStream send window audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not active.");
}

const float32 WindowSaturationThreshold = 0.75f;
TArray<FIrisDataStreamStat> StreamStats = IrisDebug::GetDataStreamStats(RepSystem);

int32 TotalResentPackets = 0;
FJsonArray SaturatedStreams;

for (int32 Idx = 0; Idx < StreamStats.Num(); ++Idx)
{
	FIrisDataStreamStat Stat = StreamStats[Idx];
	TotalResentPackets += Stat.ResentPacketCount;

	float32 WindowFillRatio = Stat.MaxSendWindowPackets > 0
		? float32(Stat.InFlightPackets) / float32(Stat.MaxSendWindowPackets)
		: 0.0f;

	if (WindowFillRatio >= WindowSaturationThreshold || Stat.ResentPacketCount > 25)
	{
		FJsonObject Item;
		Item.SetNumberField("connectionId", Stat.ConnectionId);
		Item.SetStringField("streamName", Stat.StreamName);
		Item.SetNumberField("inFlightPackets", Stat.InFlightPackets);
		Item.SetNumberField("maxSendWindow", Stat.MaxSendWindowPackets);
		Item.SetNumberField("windowFillRatio", WindowFillRatio);
		Item.SetNumberField("resentPackets", Stat.ResentPacketCount);
		SaturatedStreams.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedStreams", StreamStats.Num());
Report.SetNumberField("totalResentPackets", TotalResentPackets);
Report.SetArrayField("saturatedStreams", SaturatedStreams);

UE_LOGFMT(LogAngelscript, Log, "Iris DataStreams: {} streams checked, {} resent packets, {} saturated windows.", StreamStats.Num(), TotalResentPackets, SaturatedStreams.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
