/**
 * @version v1
 * @summary Detects StateTreeComponents stuck in Failed, Stopped, or Unset status due to missing assets or failed state selection.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-stopped-or-failed-state-tree-components
 */
/**
 * @begin detect-stopped-or-failed-state-tree-components
 * @summary Scans all runtime UStateTreeComponents via StateTreeDebug::GetActiveStates to report stopped, failed, or assetless components.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for failed StateTree component scan.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray BrokenInstances;
int32 TotalComponents = 0;
int32 HealthyRunning = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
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

		TotalComponents += 1;
		FStateTreeActiveStateReport Info = StateTreeDebug::GetActiveStates(STComp);
		if (Info.bIsRunning && !Info.AssetName.IsEmpty())
		{
			HealthyRunning += 1;
			continue;
		}

		FJsonObject Issue;
		Issue.SetStringField("actor", Actor.GetActorNameOrLabel());
		Issue.SetStringField("component", STComp.GetName());
		Issue.SetStringField("assetName", Info.AssetName.IsEmpty() ? "None" : Info.AssetName);
		Issue.SetStringField("runStatus", Info.RunStatusText);
		Issue.SetStringField("lastFailureReason", Info.LastFailureReason);
		BrokenInstances.AddObject(Issue);
		UE_LOGFMT(LogAngelscript, Warning, "StateTree on {} is {} (reason={}).", Actor.GetActorNameOrLabel(), Info.RunStatusText, Info.LastFailureReason);
	}
}

FJsonObject Report;
Report.SetNumberField("totalStateTreeComponents", TotalComponents);
Report.SetNumberField("healthyRunningCount", HealthyRunning);
Report.SetNumberField("brokenCount", BrokenInstances.Num());
Report.SetArrayField("brokenInstances", BrokenInstances);

UE_LOGFMT(LogAngelscript, Log, "StateTree health audit: {}/{} running, {} stopped or failed.", HealthyRunning, TotalComponents, BrokenInstances.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
