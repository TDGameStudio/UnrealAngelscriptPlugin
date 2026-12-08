/**
 * @version v1
 * @summary Audit Iris NetBlob splitting and partial packet reassembly queues for oversized payloads stalling connections.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-iris-blob-splitting-and-partial-packets
 */
/**
 * @begin check-iris-blob-splitting-and-partial-packets
 * @summary Inspect Iris FNetBlobManager split-blob counts and FNetBlobAssembler pending reassembly depth per connection.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris NetBlob splitting audit.");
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

const int32 HighSplitBlobThreshold = 16;
TArray<FIrisBlobConnectionStat> BlobStats = IrisDebug::GetNetBlobQueueStats(RepSystem);

int32 TotalSplitBlobsSent = 0;
int32 TotalPendingReassembly = 0;
FJsonArray CongestedConnections;

for (int32 Idx = 0; Idx < BlobStats.Num(); ++Idx)
{
	FIrisBlobConnectionStat Stat = BlobStats[Idx];
	TotalSplitBlobsSent += Stat.SplitBlobsSentCount;
	TotalPendingReassembly += Stat.PendingPartialBlobCount;

	if (Stat.PendingPartialBlobCount >= HighSplitBlobThreshold || Stat.DroppedBlobCount > 0 || Stat.LargestBlobBytes > 4096)
	{
		FJsonObject Item;
		Item.SetNumberField("connectionId", Stat.ConnectionId);
		Item.SetNumberField("splitBlobsSent", Stat.SplitBlobsSentCount);
		Item.SetNumberField("pendingPartialBlobs", Stat.PendingPartialBlobCount);
		Item.SetNumberField("droppedBlobs", Stat.DroppedBlobCount);
		Item.SetNumberField("largestBlobBytes", Stat.LargestBlobBytes);
		CongestedConnections.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("connectionCount", BlobStats.Num());
Report.SetNumberField("totalSplitBlobsSent", TotalSplitBlobsSent);
Report.SetNumberField("totalPendingReassembly", TotalPendingReassembly);
Report.SetArrayField("congestedConnections", CongestedConnections);

UE_LOGFMT(LogAngelscript, Log, "Iris NetBlob queues: {} split blobs sent, {} pending reassembly, {} congested connections.", TotalSplitBlobsSent, TotalPendingReassembly, CongestedConnections.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
