/**
 * @version v1
 * @summary Verify the quest prerequisite dependency graph is a valid DAG with zero circular unlock cycles using flat-array topological sort.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-quest-prerequisite-dag-acyclicity
 */
/**
 * @begin verify-quest-prerequisite-dag-acyclicity
 * @summary Runs Kahn's topological sort over flat quest prerequisite edge arrays from QuestDebug to detect circular quest unlock dependencies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for quest prerequisite DAG acyclicity check.");
}

TArray<FName> QuestIds;
TArray<FName> PrereqFromIds;
TArray<FName> PrereqToIds;
QuestDebug::GetQuestPrerequisiteEdges(World, QuestIds, PrereqFromIds, PrereqToIds);

TMap<FName, int32> QuestIndex;
TArray<int32> InDegree;
TArray<int32> HeadEdge;
for (int32 Idx = 0; Idx < QuestIds.Num(); ++Idx)
{
	QuestIndex.Add(QuestIds[Idx], Idx);
	InDegree.Add(0);
	HeadEdge.Add(-1);
}

TArray<int32> EdgeTo;
TArray<int32> EdgeNext;
for (int32 EIdx = 0; EIdx < PrereqFromIds.Num(); ++EIdx)
{
	int32 U = -1;
	int32 V = -1;
	if (QuestIndex.Find(PrereqFromIds[EIdx], U) && QuestIndex.Find(PrereqToIds[EIdx], V))
	{
		int32 NewEdgeIdx = EdgeTo.Num();
		EdgeTo.Add(V);
		EdgeNext.Add(HeadEdge[U]);
		HeadEdge[U] = NewEdgeIdx;
		InDegree[V] += 1;
	}
}

TArray<int32> Queue;
for (int32 Idx = 0; Idx < QuestIds.Num(); ++Idx)
{
	if (InDegree[Idx] == 0)
	{
		Queue.Add(Idx);
	}
}

int32 QueueHead = 0;
int32 VisitedCount = 0;
while (QueueHead < Queue.Num())
{
	int32 Curr = Queue[QueueHead];
	QueueHead += 1;
	VisitedCount += 1;

	int32 Edge = HeadEdge[Curr];
	while (Edge != -1)
	{
		int32 NextNode = EdgeTo[Edge];
		InDegree[NextNode] -= 1;
		if (InDegree[NextNode] == 0)
		{
			Queue.Add(NextNode);
		}
		Edge = EdgeNext[Edge];
	}
}

FJsonArray CyclicQuests;
for (int32 Idx = 0; Idx < QuestIds.Num(); ++Idx)
{
	if (InDegree[Idx] > 0)
	{
		CyclicQuests.AddString(QuestIds[Idx].ToString());
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("questCount", QuestIds.Num());
Report.SetNumberField("visitedInTopoOrder", VisitedCount);
Report.SetNumberField("cyclicQuestCount", CyclicQuests.Num());
Report.SetBoolField("isValidDag", CyclicQuests.Num() == 0);
Report.SetArrayField("cyclicQuests", CyclicQuests);

UE_LOGFMT(LogAngelscript, Log, "Quest DAG audit sorted {}/{} quests ({} in prerequisite cycles).", VisitedCount, QuestIds.Num(), CyclicQuests.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
