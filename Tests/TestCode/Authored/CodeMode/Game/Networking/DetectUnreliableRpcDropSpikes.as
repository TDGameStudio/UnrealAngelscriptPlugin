/**
 * @version v1
 * @summary Detect spikes in silently dropped unreliable RPCs caused by bandwidth saturation or unready actor channels.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-unreliable-rpc-drop-spikes
 */
/**
 * @begin detect-unreliable-rpc-drop-spikes
 * @summary Query UNetDriver dropped unreliable RPC counters by function and drop reason to diagnose bandwidth-starved gameplay calls.
 * @topic CodeMode
 */
UWorld CurrentWorld = GetCurrentWorld();
if (CurrentWorld == nullptr)
{
	Throw("No active UWorld for unreliable RPC drop inspection.");
}

UNetDriver NetDriver = CurrentWorld.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is required to inspect dropped RPC counters.");
}

TArray<FDroppedRpcCounter> DropCounters = NetDebug::GetDroppedUnreliableRpcCounters(NetDriver);

int32 DroppedDueToSaturation = 0;
int32 DroppedDueToNoChannel = 0;
int32 DroppedDueToDormancy = 0;
int32 GrandTotalDrops = 0;
FJsonArray TopDroppedFunctions;

for (int32 RowIdx = 0; RowIdx < DropCounters.Num(); ++RowIdx)
{
	FDroppedRpcCounter Counter = DropCounters[RowIdx];
	GrandTotalDrops += Counter.TotalDroppedCount;
	DroppedDueToSaturation += Counter.SaturationDropCount;
	DroppedDueToNoChannel += Counter.MissingChannelDropCount;
	DroppedDueToDormancy += Counter.DormantActorDropCount;

	if (Counter.TotalDroppedCount >= 5)
	{
		FJsonObject DropEntry;
		DropEntry.SetStringField("function", Counter.QualifiedFunctionName);
		DropEntry.SetNumberField("totalDropped", Counter.TotalDroppedCount);
		DropEntry.SetNumberField("saturationDrops", Counter.SaturationDropCount);
		DropEntry.SetNumberField("noChannelDrops", Counter.MissingChannelDropCount);
		DropEntry.SetNumberField("dormancyDrops", Counter.DormantActorDropCount);
		DropEntry.SetNumberField("dropRatePercent", Counter.DropRatePercent);
		TopDroppedFunctions.AddObject(DropEntry);
	}
}

FJsonObject Output;
Output.SetNumberField("trackedFunctions", DropCounters.Num());
Output.SetNumberField("grandTotalDrops", GrandTotalDrops);
Output.SetNumberField("droppedDueToSaturation", DroppedDueToSaturation);
Output.SetNumberField("droppedDueToNoChannel", DroppedDueToNoChannel);
Output.SetNumberField("droppedDueToDormancy", DroppedDueToDormancy);
Output.SetArrayField("spikingFunctions", TopDroppedFunctions);

UE_LOGFMT(LogAngelscript, Log, "Unreliable RPC drops: total={} (saturation={}, noChannel={}, dormancy={}).", GrandTotalDrops, DroppedDueToSaturation, DroppedDueToNoChannel, DroppedDueToDormancy);
CodeMode::SetResultJson(Output.SaveToString(false));
/** @end */
