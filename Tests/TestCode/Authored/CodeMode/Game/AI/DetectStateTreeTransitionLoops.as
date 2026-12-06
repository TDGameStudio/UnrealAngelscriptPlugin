/**
 * @version v1
 * @summary Detects StateTree transition loops and high-frequency state oscillations via StateTreeDebug::GetActiveStates.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-state-tree-transition-loops
 */
/**
 * @begin detect-state-tree-transition-loops
 * @summary Analyzes recent transition counts and repeated state-pair bounces across all UStateTreeComponents to surface transition loops.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for StateTree transition loop detection.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 MaxTransitionsPerWindow = 12;
FJsonArray LoopingInstances;
int32 AuditedCount = 0;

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

		AuditedCount += 1;
		if (Info.TransitionsLastSecond >= MaxTransitionsPerWindow || Info.bDetectedOscillationLoop)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("stateTreeAsset", Info.AssetName);
			Entry.SetNumberField("transitionsLastSecond", Info.TransitionsLastSecond);
			Entry.SetBoolField("oscillationDetected", Info.bDetectedOscillationLoop);
			Entry.SetStringField("recentTransitionTrace", Info.RecentTransitionTrace);
			LoopingInstances.AddObject(Entry);
			Warning(f"StateTree transition loop on {Actor.GetActorNameOrLabel()}: {Info.TransitionsLastSecond} transitions/sec ({Info.RecentTransitionTrace}).");
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedStateTrees", AuditedCount);
Report.SetNumberField("loopingInstanceCount", LoopingInstances.Num());
Report.SetArrayField("loopingInstances", LoopingInstances);

Log(f"StateTree loop audit: {LoopingInstances.Num()} looping instances out of {AuditedCount} running StateTrees.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
