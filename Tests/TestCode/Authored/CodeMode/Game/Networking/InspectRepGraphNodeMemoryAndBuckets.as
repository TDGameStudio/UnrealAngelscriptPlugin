/**
 * @version v1
 * @summary Inspect UReplicationGraph node memory footprint, spatial grid cell balance, and always-relevant node list sizes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-rep-graph-node-memory-and-buckets
 */
/**
 * @begin inspect-rep-graph-node-memory-and-buckets
 * @summary Query active UReplicationGraph nodes to report per-node actor counts, memory bytes, and imbalanced bucket hotspots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for UReplicationGraph node audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("No active UNetDriver found.");
}

TArray<FRepGraphNodeStat> Nodes = NetDebug::GetReplicationGraphNodeStats(NetDriver);
if (Nodes.Num() == 0)
{
	FJsonObject InactiveReport;
	InactiveReport.SetBoolField("repGraphActive", false);
	UE_LOGFMT(LogAngelscript, Log, "UReplicationGraph is not active on this UNetDriver.");
	CodeMode::SetResultJson(InactiveReport.SaveToString(false));
}
else
{
	int32 TotalGraphMemoryBytes = 0;
	int32 TotalNodeActors = 0;
	FJsonArray HeavyNodes;

	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		FRepGraphNodeStat Node = Nodes[NIdx];
		TotalGraphMemoryBytes += Node.AllocatedMemoryBytes;
		TotalNodeActors += Node.TrackedActorCount;

		if (Node.TrackedActorCount >= 200 || Node.AllocatedMemoryBytes >= 262144)
		{
			FJsonObject Item;
			Item.SetStringField("nodeClass", Node.NodeClassName);
			Item.SetStringField("nodeName", Node.NodeDebugName);
			Item.SetNumberField("trackedActors", Node.TrackedActorCount);
			Item.SetNumberField("memoryKB", float32(Node.AllocatedMemoryBytes) / 1024.0f);
			Item.SetNumberField("gatherTimeMs", Node.LastGatherTimeMs);
			HeavyNodes.AddObject(Item);
		}
	}

	FJsonObject Report;
	Report.SetBoolField("repGraphActive", true);
	Report.SetNumberField("nodeCount", Nodes.Num());
	Report.SetNumberField("totalTrackedActors", TotalNodeActors);
	Report.SetNumberField("totalMemoryKB", float32(TotalGraphMemoryBytes) / 1024.0f);
	Report.SetArrayField("heavyNodes", HeavyNodes);

	UE_LOGFMT(LogAngelscript, Log, "ReplicationGraph: {} nodes, {} actor refs, {} KB, {} heavy nodes.", Nodes.Num(), TotalNodeActors, float32(TotalGraphMemoryBytes) / 1024.0f, HeavyNodes.Num());
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
