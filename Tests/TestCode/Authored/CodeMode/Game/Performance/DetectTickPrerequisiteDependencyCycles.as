/**
 * @version v1
 * @summary Traverse FTickTaskManager prerequisite edges with iterative three-color DFS to detect circular tick dependency cycles.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-tick-prerequisite-dependency-cycles
 */
/**
 * @begin detect-tick-prerequisite-dependency-cycles
 * @summary Builds a flat CSR adjacency representation of FTickFunction prerequisites and detects back-edges indicating tick prerequisite cycles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for tick prerequisite cycle detection.");
}

auto Nodes = TickGraph::GetRegisteredTickFunctions(World);
auto Edges = TickGraph::GetPrerequisiteEdges(World);

int32 NumNodes = Nodes.Num();
TMap<int64, int32> HandleToIndex;
for (int32 Idx = 0; Idx < NumNodes; ++Idx)
{
	HandleToIndex.Add(Nodes[Idx].TickFunctionId, Idx);
}

TArray<int32> EdgeHead;
EdgeHead.SetNum(NumNodes);
for (int32 Idx = 0; Idx < NumNodes; ++Idx)
{
	EdgeHead[Idx] = -1;
}

TArray<int32> EdgeTo;
TArray<int32> EdgeNext;
for (int32 EdgeIdx = 0; EdgeIdx < Edges.Num(); ++EdgeIdx)
{
	auto Edge = Edges[EdgeIdx];
	if (!HandleToIndex.Contains(Edge.DependentId) || !HandleToIndex.Contains(Edge.PrerequisiteId))
	{
		continue;
	}
	int32 U = HandleToIndex[Edge.DependentId];
	int32 V = HandleToIndex[Edge.PrerequisiteId];
	EdgeTo.Add(V);
	EdgeNext.Add(EdgeHead[U]);
	EdgeHead[U] = EdgeTo.Num() - 1;
}

TArray<int32> Color;
Color.SetNum(NumNodes);
for (int32 Idx = 0; Idx < NumNodes; ++Idx)
{
	Color[Idx] = 0;
}

int32 CycleEdgeCount = 0;
FJsonArray CycleEdges;
TArray<int32> StackNode;
TArray<int32> StackEdge;

for (int32 Start = 0; Start < NumNodes; ++Start)
{
	if (Color[Start] != 0)
	{
		continue;
	}

	Color[Start] = 1;
	StackNode.Add(Start);
	StackEdge.Add(EdgeHead[Start]);

	while (StackNode.Num() > 0)
	{
		int32 TopIdx = StackNode.Num() - 1;
		int32 U = StackNode[TopIdx];
		int32 E = StackEdge[TopIdx];

		if (E == -1)
		{
			Color[U] = 2;
			StackNode.RemoveAt(TopIdx);
			StackEdge.RemoveAt(TopIdx);
			continue;
		}

		StackEdge[TopIdx] = EdgeNext[E];
		int32 V = EdgeTo[E];

		if (Color[V] == 1)
		{
			CycleEdgeCount += 1;
			if (CycleEdges.Num() < 25)
			{
				FJsonObject Cyc;
				Cyc.SetStringField("dependentOwner", Nodes[U].OwnerName);
				Cyc.SetStringField("prerequisiteOwner", Nodes[V].OwnerName);
				CycleEdges.AddObject(Cyc);
			}
		}
		else if (Color[V] == 0)
		{
			Color[V] = 1;
			StackNode.Add(V);
			StackEdge.Add(EdgeHead[V]);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("tickFunctionCount", NumNodes);
Report.SetNumberField("prerequisiteEdgeCount", EdgeTo.Num());
Report.SetNumberField("cycleEdgeCount", CycleEdgeCount);
Report.SetArrayField("cycleEdges", CycleEdges);

if (CycleEdgeCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} circular tick prerequisite edges across {} tick functions.", CycleEdgeCount, NumNodes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Tick prerequisite DAG is acyclic ({} nodes, {} edges).", NumNodes, EdgeTo.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
