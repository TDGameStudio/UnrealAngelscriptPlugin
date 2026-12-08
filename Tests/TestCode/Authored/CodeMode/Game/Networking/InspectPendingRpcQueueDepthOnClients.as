/**
 * @version v1
 * @summary Inspect pending RPC queues blocked on unmapped NetGUID actor references inside client actor channels.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-pending-rpc-queue-depth-on-clients
 */
/**
 * @begin inspect-pending-rpc-queue-depth-on-clients
 * @summary Query UActorChannel queued RPC buffers waiting on unmapped object GUIDs to catch stalled client gameplay callbacks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for pending RPC queue depth audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const float32 StaleQueueAgeSeconds = 2.0f;
TArray<FPendingRpcQueueEntry> QueuedEntries = NetDebug::GetPendingUnmappedRpcQueues(NetDriver);

int32 TotalQueuedRpcs = 0;
int32 StaleQueues = 0;
FJsonArray BlockedChannels;

for (int32 QIdx = 0; QIdx < QueuedEntries.Num(); ++QIdx)
{
	FPendingRpcQueueEntry Entry = QueuedEntries[QIdx];
	TotalQueuedRpcs += Entry.QueuedRpcCount;

	if (Entry.OldestQueuedAgeSeconds >= StaleQueueAgeSeconds)
	{
		StaleQueues += 1;
	}

	if (Entry.QueuedRpcCount > 0)
	{
		FJsonObject ChanObj;
		ChanObj.SetStringField("actorName", Entry.ActorName);
		ChanObj.SetNumberField("channelIndex", Entry.ChannelIndex);
		ChanObj.SetNumberField("queuedRpcCount", Entry.QueuedRpcCount);
		ChanObj.SetNumberField("unmappedGuidCount", Entry.UnmappedGuidCount);
		ChanObj.SetNumberField("oldestAgeSeconds", Entry.OldestQueuedAgeSeconds);
		BlockedChannels.AddObject(ChanObj);
	}
}

FJsonObject Report;
Report.SetNumberField("channelsWithQueuedRpcs", BlockedChannels.Num());
Report.SetNumberField("totalQueuedRpcs", TotalQueuedRpcs);
Report.SetNumberField("staleQueueCount", StaleQueues);
Report.SetArrayField("blockedChannels", BlockedChannels);

UE_LOGFMT(LogAngelscript, Log, "Pending unmapped RPC queues: {} RPCs across {} channels ({} older than {}s).", TotalQueuedRpcs, BlockedChannels.Num(), StaleQueues, StaleQueueAgeSeconds);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
