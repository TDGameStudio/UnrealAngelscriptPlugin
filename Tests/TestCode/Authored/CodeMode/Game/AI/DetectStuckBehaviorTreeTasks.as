/**
 * @version v1
 * @summary Detects BehaviorTree latent tasks stuck in InProgress beyond expected duration thresholds via BTDebug::GetActiveState.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-stuck-behavior-tree-tasks
 */
/**
 * @begin detect-stuck-behavior-tree-tasks
 * @summary Flags UBehaviorTreeComponent instances whose active latent task has exceeded 15 seconds without finishing or aborting.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stuck BehaviorTree task detection.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

float64 StuckDurationThresholdSec = 15.0;
FJsonArray StuckTasks;
int32 InspectedTrees = 0;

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
	if (!State.bIsRunning || State.ActiveTaskName.IsEmpty())
	{
		continue;
	}

	InspectedTrees += 1;
	if (State.bIsLatentTaskInProgress && State.ActiveTaskElapsedSeconds > StuckDurationThresholdSec)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("pawn", AI.GetPawn() != nullptr ? AI.GetPawn().GetActorNameOrLabel() : "None");
		Entry.SetStringField("rootTree", State.RootTreeAssetName);
		Entry.SetStringField("stuckTask", State.ActiveTaskName);
		Entry.SetNumberField("elapsedSeconds", State.ActiveTaskElapsedSeconds);
		Entry.SetStringField("branchPath", State.ActiveBranchPath);
		StuckTasks.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Stuck BT task on {}: {} running for {}s.", AI.GetActorNameOrLabel(), State.ActiveTaskName, State.ActiveTaskElapsedSeconds);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedTrees", InspectedTrees);
Report.SetNumberField("thresholdSeconds", StuckDurationThresholdSec);
Report.SetNumberField("stuckTaskCount", StuckTasks.Num());
Report.SetArrayField("stuckTasks", StuckTasks);

UE_LOGFMT(LogAngelscript, Log, "Stuck BT task audit: {} latent tasks exceeded {}s across {} trees.", StuckTasks.Num(), StuckDurationThresholdSec, InspectedTrees);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
