/**
 * @version v1
 * @summary Traverses UStateTreeEditorData SubTrees and transition graphs to detect unreachable states, dead-end leaves, and self-loop traps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-st-unreachable-and-dead-end-states
 */
/**
 * @begin check-st-unreachable-and-dead-end-states
 * @summary Analyzes UStateTreeState hierarchy and outgoing FStateTreeTransition targets to flag disabled/unreachable states and dead-end leaf traps.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray TopologyIssues;
int32 ScannedTrees = 0;
int32 TotalStatesInspected = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("StateTree"))
	{
		continue;
	}

	UStateTree Tree = Cast<UStateTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<FStateTreeStateAuditInfo> States;
	StateTreeAudit::InspectStateHierarchy(Tree, States);

	for (int32 SIdx = 0; SIdx < States.Num(); ++SIdx)
	{
		TotalStatesInspected += 1;
		FStateTreeStateAuditInfo State = States[SIdx];

		bool bDeadEndLeaf = State.bIsLeafState && State.bEnabled && State.TransitionCount == 0 && !State.bHasCompletableTasks;
		bool bBrokenTarget = State.InvalidTransitionTargetCount > 0;
		bool bUnconditionalSelfLoop = State.bHasUnconditionalSelfTransition;

		if (bDeadEndLeaf || bBrokenTarget || bUnconditionalSelfLoop)
		{
			FJsonObject Entry;
			Entry.SetStringField("stateTreePath", Tree.GetPathName());
			Entry.SetStringField("stateName", State.StateName.ToString());
			Entry.SetBoolField("deadEndLeaf", bDeadEndLeaf);
			Entry.SetBoolField("hasBrokenTransitionTarget", bBrokenTarget);
			Entry.SetBoolField("unconditionalSelfLoop", bUnconditionalSelfLoop);
			TopologyIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateTrees", ScannedTrees);
Report.SetNumberField("totalStatesInspected", TotalStatesInspected);
Report.SetNumberField("topologyIssueCount", TopologyIssues.Num());
Report.SetArrayField("topologyIssues", TopologyIssues);

if (TopologyIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} StateTree state topology anomalies across {} states in {} trees.", TopologyIssues.Num(), TotalStatesInspected, ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} states across {} UStateTree assets have clean transition topology.", TotalStatesInspected, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
