/**
 * @version v1
 * @summary Analyze longest tick prerequisite chain depth across FTickTaskManager to identify deep serial dependency bottlenecks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * analyze-tick-prerequisite-chain-depth
 */
/**
 * @begin analyze-tick-prerequisite-chain-depth
 * @summary Computes topological longest-path depths over flat tick prerequisite edge lists and flags chains exceeding depth five.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for tick prerequisite chain depth analysis.");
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
TArray<int32> InDegree;
TArray<int32> Depth;
EdgeHead.SetNum(NumNodes);
InDegree.SetNum(NumNodes);
Depth.SetNum(NumNodes);
for (int32 Idx = 0; Idx < NumNodes; ++Idx)
{
	EdgeHead[Idx] = -1;
	InDegree[Idx] = 0;
	Depth[Idx] = 0;
}

TArray<int32> EdgeTo;
TArray<int32> EdgeNext;
for (int32 EdgeIdx = 0; EdgeIdx < Edges.Num(); ++EdgeIdx)
{
	auto Edge = Edges[EdgeIdx];
	if (!HandleToIndex.Contains(Edge.PrerequisiteId) || !HandleToIndex.Contains(Edge.DependentId))
	{
		continue;
	}
	int32 PrereqIdx = HandleToIndex[Edge.PrerequisiteId];
	int32 DepIdx = HandleToIndex[Edge.DependentId];
	EdgeTo.Add(DepIdx);
	EdgeNext.Add(EdgeHead[PrereqIdx]);
	EdgeHead[PrereqIdx] = EdgeTo.Num() - 1;
	InDegree[DepIdx] = InDegree[DepIdx] + 1;
}

TArray<int32> Queue;
for (int32 Idx = 0; Idx < NumNodes; ++Idx)
{
	if (InDegree[Idx] == 0)
	{
		Queue.Add(Idx);
	}
}

int32 QueueHead = 0;
int32 MaxChainDepth = 0;
while (QueueHead < Queue.Num())
{
	int32 U = Queue[QueueHead];
	QueueHead += 1;

	int32 E = EdgeHead[U];
	while (E != -1)
	{
		int32 V = EdgeTo[E];
		int32 CandidateDepth = Depth[U] + 1;
		if (CandidateDepth > Depth[V])
		{
			Depth[V] = CandidateDepth;
			if (CandidateDepth > MaxChainDepth)
			{
				MaxChainDepth = CandidateDepth;
			}
		}
		InDegree[V] = InDegree[V] - 1;
		if (InDegree[V] == 0)
		{
			Queue.Add(V);
		}
		E = EdgeNext[E];
	}
}

FJsonArray DeepChains;
int32 DeepNodeCount = 0;
for (int32 Idx = 0; Idx < NumNodes; ++Idx)
{
	if (Depth[Idx] >= 5)
	{
		DeepNodeCount += 1;
		if (DeepChains.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("ownerName", Nodes[Idx].OwnerName);
			Item.SetStringField("ownerClass", Nodes[Idx].OwnerClassName);
			Item.SetNumberField("chainDepth", Depth[Idx]);
			DeepChains.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("tickFunctionCount", NumNodes);
Report.SetNumberField("prerequisiteEdgeCount", EdgeTo.Num());
Report.SetNumberField("maxChainDepth", MaxChainDepth);
Report.SetNumberField("nodesAtDepthFiveOrMore", DeepNodeCount);
Report.SetArrayField("deepChainSamples", DeepChains);

UE_LOGFMT(LogAngelscript, Log, "Tick prerequisite chain depth: max depth={}, {} nodes at depth >= 5.", MaxChainDepth, DeepNodeCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
