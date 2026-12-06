/**
 * @version v1
 * @summary Inspects BehaviorTreeComponent pending execution requests and lock flags via Clang C++ internals to detect stalled tree restarts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-bt-execution-request-queue
 */
/**
 * @begin inspect-bt-execution-request-queue
 * @summary Checks UBehaviorTreeComponent pending restart flags, lock counts, and instance stack depth via BTDebug::GetActiveState.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for BehaviorTree request queue audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray LockedOrQueuedTrees;
int32 CheckedCount = 0;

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

	CheckedCount += 1;
	FBTActiveStateInfo State = BTDebug::GetActiveState(BTComp);
	if (State.PendingExecutionRequestCount > 0 || State.bHasDeferredStop || State.InstanceStackDepth > 4)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("rootTree", State.RootTreeAssetName);
		Entry.SetNumberField("pendingRequests", State.PendingExecutionRequestCount);
		Entry.SetBoolField("hasDeferredStop", State.bHasDeferredStop);
		Entry.SetNumberField("instanceStackDepth", State.InstanceStackDepth);
		LockedOrQueuedTrees.AddObject(Entry);
		Warning(f"BT {AI.GetActorNameOrLabel()} has {State.PendingExecutionRequestCount} pending requests (stackDepth={State.InstanceStackDepth}).");
	}
}

FJsonObject Report;
Report.SetNumberField("checkedBehaviorTrees", CheckedCount);
Report.SetNumberField("flaggedCount", LockedOrQueuedTrees.Num());
Report.SetArrayField("flaggedTrees", LockedOrQueuedTrees);

Log(f"BehaviorTree request queue audit: {LockedOrQueuedTrees.Num()} trees with queued/deep-stack anomalies out of {CheckedCount}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
