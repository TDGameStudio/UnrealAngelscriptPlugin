/**
 * @version v1
 * @summary Detects BehaviorTree observer abort thrashing where AI agents oscillate rapidly between branches every few frames.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-bt-rapid-abort-thrashing
 */
/**
 * @begin check-bt-rapid-abort-thrashing
 * @summary Queries BTDebug::GetActiveState search and abort counters to identify BehaviorTrees suffering from decorator abort loops.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for BehaviorTree abort thrashing audit.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

int32 MaxAbortsPerSecond = 8;
FJsonArray ThrashingTrees;
int32 AuditedCount = 0;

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

	AuditedCount += 1;
	if (State.RecentAbortsPerSecond >= MaxAbortsPerSecond || State.SearchStepsLastTick > 64)
	{
		FJsonObject Entry;
		Entry.SetStringField("controller", AI.GetActorNameOrLabel());
		Entry.SetStringField("rootTree", State.RootTreeAssetName);
		Entry.SetNumberField("abortsPerSecond", State.RecentAbortsPerSecond);
		Entry.SetNumberField("searchStepsLastTick", State.SearchStepsLastTick);
		Entry.SetStringField("lastAbortingDecorator", State.LastAbortingDecoratorName);
		ThrashingTrees.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "BT thrashing on {}: {} aborts/sec by {}.", AI.GetActorNameOrLabel(), State.RecentAbortsPerSecond, State.LastAbortingDecoratorName);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTrees", AuditedCount);
Report.SetNumberField("thrashingCount", ThrashingTrees.Num());
Report.SetArrayField("thrashingTrees", ThrashingTrees);

UE_LOGFMT(LogAngelscript, Log, "BehaviorTree abort thrash audit: {} thrashing agents out of {} running trees.", ThrashingTrees.Num(), AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
