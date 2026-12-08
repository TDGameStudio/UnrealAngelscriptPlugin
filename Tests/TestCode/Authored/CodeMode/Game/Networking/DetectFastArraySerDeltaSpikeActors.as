/**
 * @version v1
 * @summary Detect FFastArraySerializer properties triggering frequent full resends instead of incremental delta updates.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-fast-array-ser-delta-spike-actors
 */
/**
 * @begin detect-fast-array-ser-delta-spike-actors
 * @summary Query custom NetDeltaSerialize statistics on active FObjectReplicators to identify FastArray properties causing bandwidth spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for FastArray delta serialization audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const int32 SpikeByteThreshold = 2048;
TArray<FNetDeltaSerializeStat> DeltaStats;
NetDebug::CollectNetDeltaSerializeStats(NetDriver, DeltaStats);

int32 SpikeCount = 0;
int32 TotalDeltaBytes = 0;
FJsonArray SpikeEntries;

for (int32 Index = 0; Index < DeltaStats.Num(); ++Index)
{
	FNetDeltaSerializeStat Stat = DeltaStats[Index];
	TotalDeltaBytes += Stat.BytesSentLastWindow;

	if (Stat.BytesSentLastWindow >= SpikeByteThreshold || Stat.FullResendCount > 0)
	{
		SpikeCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Stat.ActorName);
		Item.SetStringField("property", Stat.PropertyName);
		Item.SetNumberField("arrayElementCount", Stat.ArrayElementCount);
		Item.SetNumberField("bytesSentLastWindow", Stat.BytesSentLastWindow);
		Item.SetNumberField("fullResendCount", Stat.FullResendCount);
		SpikeEntries.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("trackedFastArrays", DeltaStats.Num());
Report.SetNumberField("totalDeltaBytes", TotalDeltaBytes);
Report.SetNumberField("spikeCount", SpikeCount);
Report.SetArrayField("spikes", SpikeEntries);

UE_LOGFMT(LogAngelscript, Log, "FastArray delta audit: {} tracked arrays, {} bytes sent, {} spike or full-resend offenders.", DeltaStats.Num(), TotalDeltaBytes, SpikeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
