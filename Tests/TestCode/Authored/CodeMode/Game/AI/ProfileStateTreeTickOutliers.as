/**
 * @version v1
 * @summary Audits StateTree per-instance tick duration outliers to pinpoint expensive evaluators or tasks exceeding AI frame budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-state-tree-tick-outliers
 */
/**
 * @begin profile-state-tree-tick-outliers
 * @summary Collects LastTickDurationMs and MaxTickDurationMs from StateTreeDebug::GetActiveStates and flags instances over 0.5ms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for StateTree tick duration audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

float64 BudgetMs = 0.5;
FJsonArray SlowInstances;
float64 TotalTickMs = 0.0;
float64 WorstTickMs = 0.0;
int32 ActiveCount = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStateTreeComponent> STComps;
	Actor.GetComponentsByClass(STComps);
	for (int32 CompIdx = 0; CompIdx < STComps.Num(); ++CompIdx)
	{
		UStateTreeComponent STComp = STComps[CompIdx];
		if (STComp == nullptr)
		{
			continue;
		}

		FStateTreeActiveStateReport Info = StateTreeDebug::GetActiveStates(STComp);
		if (!Info.bIsRunning)
		{
			continue;
		}

		ActiveCount += 1;
		TotalTickMs += Info.LastTickDurationMs;
		if (Info.LastTickDurationMs > WorstTickMs)
		{
			WorstTickMs = Info.LastTickDurationMs;
		}

		if (Info.LastTickDurationMs > BudgetMs || Info.MaxTickDurationMs > BudgetMs * 2.0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("stateTreeAsset", Info.AssetName);
			Entry.SetStringField("leafState", Info.ActiveLeafStateName);
			Entry.SetNumberField("lastTickMs", Info.LastTickDurationMs);
			Entry.SetNumberField("maxTickMs", Info.MaxTickDurationMs);
			SlowInstances.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("activeStateTrees", ActiveCount);
Report.SetNumberField("totalTickMs", TotalTickMs);
Report.SetNumberField("worstTickMs", WorstTickMs);
Report.SetNumberField("outlierCount", SlowInstances.Num());
Report.SetArrayField("outliers", SlowInstances);

UE_LOGFMT(LogAngelscript, Log, "StateTree tick audit: {}ms total across {} instances ({} over {}ms budget).", TotalTickMs, ActiveCount, SlowInstances.Num(), BudgetMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
