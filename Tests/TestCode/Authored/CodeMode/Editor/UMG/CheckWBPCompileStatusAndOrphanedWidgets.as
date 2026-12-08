/**
 * @version v1
 * @summary Audit UWidgetBlueprint compile status and detect orphaned UWidget objects stranded outside the RootWidget hierarchy.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-wbp-compile-status-and-orphaned-widgets
 */
/**
 * @begin check-wbp-compile-status-and-orphaned-widgets
 * @summary Compares UWidgetTree::AllWidgets against widgets reachable from RootWidget and flags compile errors or warnings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray CompileFailures;
FJsonArray OrphanedWidgetFindings;
int32 ScannedBlueprints = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	if (WidgetBP.Status == EBlueprintStatus::BS_Error || WidgetBP.Status == EBlueprintStatus::BS_UpToDateWithWarnings)
	{
		FJsonObject CompileIssue;
		CompileIssue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		CompileIssue.SetBoolField("hasError", WidgetBP.Status == EBlueprintStatus::BS_Error);
		CompileFailures.AddObject(CompileIssue);
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	if (Tree == nullptr)
	{
		continue;
	}

	TArray<UWidget> ReachableWidgets;
	Tree.GetAllWidgets(ReachableWidgets);
	TArray<UWidget> RawAllWidgets = UMGAudit::GetRawWidgetTreeObjects(Tree);

	for (int32 RIdx = 0; RIdx < RawAllWidgets.Num(); ++RIdx)
	{
		UWidget Candidate = RawAllWidgets[RIdx];
		if (Candidate != nullptr && !ReachableWidgets.Contains(Candidate))
		{
			FJsonObject Orphan;
			Orphan.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Orphan.SetStringField("orphanedWidgetName", Candidate.GetName());
			Orphan.SetStringField("widgetClass", Candidate.GetClass().GetName());
			OrphanedWidgetFindings.AddObject(Orphan);
		}
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("compileIssueCount", CompileFailures.Num());
Report.SetArrayField("compileIssues", CompileFailures);
Report.SetNumberField("orphanedWidgetCount", OrphanedWidgetFindings.Num());
Report.SetArrayField("orphanedWidgets", OrphanedWidgetFindings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} WidgetBlueprints ({} compile issues, {} orphaned WidgetTree objects).", ScannedBlueprints, CompileFailures.Num(), OrphanedWidgetFindings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
