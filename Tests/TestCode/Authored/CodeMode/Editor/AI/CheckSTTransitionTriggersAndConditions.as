/**
 * @version v1
 * @summary Audits FStateTreeTransition triggers, event GameplayTags, and delay settings across UStateTree assets to catch misfiring transitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-st-transition-triggers-and-conditions
 */
/**
 * @begin check-st-transition-triggers-and-conditions
 * @summary Inspects every FStateTreeTransition on UStateTreeState nodes for empty OnEvent tags, missing triggers, and invalid delay ranges.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray TransitionIssues;
int32 ScannedTrees = 0;
int32 TotalTransitions = 0;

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
	TArray<FStateTreeTransitionAuditInfo> Transitions;
	StateTreeAudit::InspectAllTransitions(Tree, Transitions);

	for (int32 TIdx = 0; TIdx < Transitions.Num(); ++TIdx)
	{
		TotalTransitions += 1;
		FStateTreeTransitionAuditInfo Trans = Transitions[TIdx];

		bool bNoTrigger = Trans.Trigger == EStateTreeTransitionTrigger::None;
		bool bOnEventMissingTag = Trans.Trigger == EStateTreeTransitionTrigger::OnEvent && !Trans.RequiredEventTag.IsValid();
		bool bInvalidDelay = Trans.bDelayTransition && (Trans.DelayDuration < 0.0f || Trans.DelayRandomVariance < 0.0f);

		if (bNoTrigger || bOnEventMissingTag || bInvalidDelay)
		{
			FJsonObject Entry;
			Entry.SetStringField("stateTreePath", Tree.GetPathName());
			Entry.SetStringField("ownerStateName", Trans.OwnerStateName.ToString());
			Entry.SetNumberField("transitionIndex", Trans.TransitionIndex);
			Entry.SetBoolField("missingTrigger", bNoTrigger);
			Entry.SetBoolField("onEventMissingTag", bOnEventMissingTag);
			Entry.SetBoolField("invalidDelayRange", bInvalidDelay);
			TransitionIssues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateTrees", ScannedTrees);
Report.SetNumberField("totalTransitions", TotalTransitions);
Report.SetNumberField("transitionIssueCount", TransitionIssues.Num());
Report.SetArrayField("transitionIssues", TransitionIssues);

if (TransitionIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} misconfigured StateTree transitions across {} transitions in {} trees.", TransitionIssues.Num(), TotalTransitions, ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} transitions across {} UStateTree assets have valid triggers, event tags, and delay bounds.", TotalTransitions, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
