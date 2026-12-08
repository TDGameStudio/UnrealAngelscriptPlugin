/**
 * @version v1
 * @summary Batch-prune unused bIsVariable flags on static leaf widgets in UWidgetBlueprint::WidgetTree and mark blueprints structurally modified.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 * @topic Cap:BPGraph
 *
 * batch-prune-unused-is-variable-flags-in-widget-tree
 */
/**
 * @begin prune-unused-widget-is-variable-flags
 * @summary Clears bIsVariable on unreferenced leaf widgets inside WidgetTree with dry-run protection, undo tracking, and blueprint recompilation.
 * @topic CodeMode
 */
bool bDryRun = CodeMode::SessionHas("umg_prune_variables_apply") ? (CodeMode::SessionGet("umg_prune_variables_apply") != "true") : true;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
Report.SetBoolField("dryRun", bDryRun);

FJsonArray PrunedEntries;
int32 RecompiledBlueprints = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	if (Tree == nullptr)
	{
		continue;
	}

	TArray<FName> UnusedVars = BlueprintAudit::GetUnusedVariables(WidgetBP);
	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	bool bModifiedThisAsset = false;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Widget = AllWidgets[WIdx];
		if (Widget == nullptr || !Widget.bIsVariable)
		{
			continue;
		}

		bool bIsSafeLeaf = Cast<USpacer>(Widget) != nullptr
			|| Cast<UBorder>(Widget) != nullptr
			|| Cast<UImage>(Widget) != nullptr
			|| Cast<UTextBlock>(Widget) != nullptr;
		if (!bIsSafeLeaf || !UnusedVars.Contains(Widget.GetFName()))
		{
			continue;
		}

		if (!bDryRun)
		{
			if (!bModifiedThisAsset)
			{
				WidgetBP.Modify();
				Tree.Modify();
			}
			Widget.Modify();
			Widget.bIsVariable = false;
		}

		bModifiedThisAsset = true;
		FJsonObject Item;
		Item.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		Item.SetStringField("widgetName", Widget.GetName());
		Item.SetStringField("widgetClass", Widget.GetClass().GetName());
		PrunedEntries.AddObject(Item);
	}

	if (bModifiedThisAsset)
	{
		RecompiledBlueprints += 1;
		if (!bDryRun)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
			FKismetEditorUtilities::CompileBlueprint(WidgetBP);
		}
	}
}

Report.SetNumberField("affectedBlueprints", RecompiledBlueprints);
Report.SetNumberField("prunedVariableCount", PrunedEntries.Num());
Report.SetArrayField("prunedVariables", PrunedEntries);

UE_LOGFMT(LogAngelscript, Log, "Prune unused bIsVariable pass (dryRun={}) targeted {} widgets across {} WidgetBlueprints.", bDryRun, PrunedEntries.Num(), RecompiledBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
