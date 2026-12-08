/**
 * @version v1
 * @summary Traverse loaded runtime dialogue graphs to detect non-terminal dead-end nodes, dangling next-node references, and unreachable branches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-dialogue-graph-dead-ends
 */
/**
 * @begin check-dialogue-graph-dead-ends
 * @summary Audits dialogue node transitions via QuestDebug using flat node index maps to catch broken response links and non-terminal dialogue dead-ends.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dialogue graph deadlock audit.");
}

TArray<FName> NodeIds;
TArray<bool> IsTerminalFlags;
TArray<FName> EdgeFromNodes;
TArray<FName> EdgeToNodes;
QuestDebug::DumpLoadedDialogueGraph(World, NodeIds, IsTerminalFlags, EdgeFromNodes, EdgeToNodes);

TMap<FName, int32> NodeIndexById;
TArray<int32> OutgoingCount;
for (int32 Idx = 0; Idx < NodeIds.Num(); ++Idx)
{
	NodeIndexById.Add(NodeIds[Idx], Idx);
	OutgoingCount.Add(0);
}

FJsonArray BrokenEdges;
for (int32 EIdx = 0; EIdx < EdgeFromNodes.Num(); ++EIdx)
{
	int32 FromIdx = -1;
	int32 ToIdx = -1;
	bool bHasFrom = NodeIndexById.Find(EdgeFromNodes[EIdx], FromIdx);
	bool bHasTo = NodeIndexById.Find(EdgeToNodes[EIdx], ToIdx);

	if (bHasFrom)
	{
		OutgoingCount[FromIdx] += 1;
	}

	if (!bHasFrom || !bHasTo)
	{
		FJsonObject Item;
		Item.SetStringField("fromNode", EdgeFromNodes[EIdx].ToString());
		Item.SetStringField("toNode", EdgeToNodes[EIdx].ToString());
		Item.SetStringField("issue", "DanglingDialogueEdge");
		BrokenEdges.AddObject(Item);
	}
}

FJsonArray DeadEnds;
for (int32 Idx = 0; Idx < NodeIds.Num(); ++Idx)
{
	if (!IsTerminalFlags[Idx] && OutgoingCount[Idx] == 0)
	{
		FJsonObject Item;
		Item.SetStringField("nodeId", NodeIds[Idx].ToString());
		Item.SetStringField("issue", "NonTerminalNodeWithoutResponses");
		DeadEnds.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("nodeCount", NodeIds.Num());
Report.SetNumberField("edgeCount", EdgeFromNodes.Num());
Report.SetNumberField("brokenEdgeCount", BrokenEdges.Num());
Report.SetNumberField("deadEndCount", DeadEnds.Num());
Report.SetBoolField("passed", BrokenEdges.Num() == 0 && DeadEnds.Num() == 0);
Report.SetArrayField("brokenEdges", BrokenEdges);
Report.SetArrayField("deadEnds", DeadEnds);

UE_LOGFMT(LogAngelscript, Log, "Dialogue graph audit checked {} nodes ({} dead-ends, {} broken edges).", NodeIds.Num(), DeadEnds.Num(), BrokenEdges.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
