/**
 * @version v1
 * @summary Detect FTickFunction prerequisites that cross ETickingGroup boundaries and force tick group demotion across physics barriers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-cross-tick-group-prereqs
 */
/**
 * @begin check-cross-tick-group-prereqs
 * @summary Inspects prerequisite edges in FTickTaskManager and flags dependent functions whose prerequisite lives in a later ETickingGroup.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for cross-tick-group prerequisite audit.");
}

auto Nodes = TickGraph::GetRegisteredTickFunctions(World);
auto Edges = TickGraph::GetPrerequisiteEdges(World);

TMap<int64, int32> HandleToIndex;
for (int32 Idx = 0; Idx < Nodes.Num(); ++Idx)
{
	HandleToIndex.Add(Nodes[Idx].TickFunctionId, Idx);
}

int32 CrossGroupCount = 0;
int32 BackwardGroupDemotionCount = 0;
FJsonArray Demotions;

for (int32 EdgeIdx = 0; EdgeIdx < Edges.Num(); ++EdgeIdx)
{
	auto Edge = Edges[EdgeIdx];
	if (!HandleToIndex.Contains(Edge.DependentId) || !HandleToIndex.Contains(Edge.PrerequisiteId))
	{
		continue;
	}

	auto DepNode = Nodes[HandleToIndex[Edge.DependentId]];
	auto PrereqNode = Nodes[HandleToIndex[Edge.PrerequisiteId]];

	int32 DepGroup = int32(DepNode.TickGroup);
	int32 PrereqGroup = int32(PrereqNode.TickGroup);

	if (DepGroup != PrereqGroup)
	{
		CrossGroupCount += 1;
		if (PrereqGroup > DepGroup)
		{
			BackwardGroupDemotionCount += 1;
			if (Demotions.Num() < 40)
			{
				FJsonObject Item;
				Item.SetStringField("dependentOwner", DepNode.OwnerName);
				Item.SetStringField("dependentGroup", FString::Format("{}", DepNode.TickGroup));
				Item.SetStringField("prerequisiteOwner", PrereqNode.OwnerName);
				Item.SetStringField("prerequisiteGroup", FString::Format("{}", PrereqNode.TickGroup));
				Demotions.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalPrerequisiteEdges", Edges.Num());
Report.SetNumberField("crossGroupEdgeCount", CrossGroupCount);
Report.SetNumberField("forcedDemotionEdgeCount", BackwardGroupDemotionCount);
Report.SetArrayField("forcedDemotions", Demotions);

UE_LOGFMT(LogAngelscript, Log, "Cross-group tick prerequisites: {} cross-group edges, {} forced tick group demotions.", CrossGroupCount, BackwardGroupDemotionCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
