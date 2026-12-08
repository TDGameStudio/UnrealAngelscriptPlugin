/**
 * @version v1
 * @summary Audits Composure ACompositingElement actor hierarchies for missing target cameras, broken input links, and invalid output passes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-composure-element-tree-and-input-links
 */
/**
 * @begin check-composure-element-tree-and-input-links
 * @summary Scans all ACompositingElement actors in the active editor world to validate camera bindings, input pass validity, and non-circular comp trees.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray CompIssues;
int32 InspectedElements = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !VpAudit::IsCompositingElementActor(Actor))
	{
		continue;
	}

	InspectedElements += 1;
	bool bIsRootComp = VpAudit::IsComposureRootElement(Actor);
	bool bHasTargetCamera = VpAudit::HasComposureTargetCamera(Actor);
	int32 BrokenInputLinks = VpAudit::CountComposureBrokenInputLinks(Actor);
	bool bHasCycle = VpAudit::HasComposureDependencyCycle(Actor);
	int32 EnabledOutputPasses = VpAudit::GetComposureEnabledOutputPassCount(Actor);

	bool bFlagged = (!bHasTargetCamera && !bIsRootComp) || BrokenInputLinks > 0 || bHasCycle || (bIsRootComp && EnabledOutputPasses == 0);
	if (bFlagged)
	{
		FJsonObject Entry;
		Entry.SetStringField("elementLabel", Actor.GetActorNameOrLabel());
		Entry.SetBoolField("isRootComp", bIsRootComp);
		Entry.SetBoolField("hasTargetCamera", bHasTargetCamera);
		Entry.SetNumberField("brokenInputLinks", BrokenInputLinks);
		Entry.SetBoolField("hasDependencyCycle", bHasCycle);
		Entry.SetNumberField("enabledOutputPasses", EnabledOutputPasses);
		CompIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedCompositingElements", InspectedElements);
Report.SetNumberField("issueCount", CompIssues.Num());
Report.SetArrayField("compIssues", CompIssues);

if (CompIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Composure hierarchy audit found {} compositing elements with broken links, missing cameras, or cycles.", CompIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} Composure elements with clean camera bindings and acyclic input graphs.", InspectedElements);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
