/**
 * @version v1
 * @summary Dumps the active BehaviorTree composite, task, decorator, and service execution stack for every running AI agent.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-behavior-tree-active-node-stacks
 */
/**
 * @begin inspect-behavior-tree-active-node-stacks
 * @summary Queries BTDebug::GetActiveState across all UBehaviorTreeComponents to report active tasks, services, and tree distribution.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for BehaviorTree active stack inspection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

TMap<FString, int32> ActiveTaskHistogram;
FJsonArray AgentStacks;
int32 RunningTrees = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UBehaviorTreeComponent BTComp = Cast<UBehaviorTreeComponent>(AI.GetBrainComponent());
	if (BTComp == nullptr)
	{
		continue;
	}

	FBTActiveStateInfo State = BTDebug::GetActiveState(BTComp);
	if (!State.bIsRunning)
	{
		continue;
	}

	RunningTrees += 1;
	int32 TaskHits = 0;
	ActiveTaskHistogram.Find(State.ActiveTaskName, TaskHits);
	ActiveTaskHistogram.Add(State.ActiveTaskName, TaskHits + 1);

	FJsonObject Entry;
	Entry.SetStringField("controller", AI.GetActorNameOrLabel());
	Entry.SetStringField("rootTree", State.RootTreeAssetName);
	Entry.SetStringField("activeTask", State.ActiveTaskName);
	Entry.SetStringField("activeCompositePath", State.ActiveBranchPath);
	Entry.SetNumberField("activeServiceCount", State.ActiveServiceNames.Num());
	Entry.SetNumberField("taskElapsedSeconds", State.ActiveTaskElapsedSeconds);
	AgentStacks.AddObject(Entry);
}

FJsonObject TaskDistJson;
for (auto& __Pair : ActiveTaskHistogram)
{
	auto TaskName = __Pair.Key;
	auto Count = __Pair.Value;
	TaskDistJson.SetNumberField(TaskName, Count);
}

FJsonObject Report;
Report.SetNumberField("runningBehaviorTrees", RunningTrees);
Report.SetObjectField("activeTaskDistribution", TaskDistJson);
Report.SetArrayField("agentStacks", AgentStacks);

UE_LOGFMT(LogAngelscript, Log, "BehaviorTree stack inspection: {} active trees across {} distinct leaf tasks.", RunningTrees, ActiveTaskHistogram.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
