/**
 * @version v1
 * @summary Batch-convert decorative UTextBlock and UImage widgets in UWidgetBlueprint::WidgetTree from Visible to HitTestInvisible with undo support.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * batch-set-decorative-widgets-hit-test-invisible
 */
/**
 * @begin batch-set-decorative-widgets-hit-test-invisible
 * @summary Performs an undo-safe structural mutation on decorative leaf widgets in WidgetTree to eliminate unnecessary Slate hit-test overhead.
 * @topic CodeMode
 */
bool bDryRun = CodeMode::SessionHas("umg_apply_mutations") ? (CodeMode::SessionGet("umg_apply_mutations") != "true") : true;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/HUD"), Assets, true);

FJsonObject Report;
Report.SetBoolField("dryRun", bDryRun);

FJsonArray ModifiedWidgets;
int32 ModifiedBlueprints = 0;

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

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);
	bool bBlueprintTouched = false;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Widget = AllWidgets[WIdx];
		if (Widget == nullptr)
		{
			continue;
		}

		bool bIsDecorative = Cast<UTextBlock>(Widget) != nullptr || Cast<UImage>(Widget) != nullptr;
		if (!bIsDecorative || Widget.GetVisibility() != ESlateVisibility::Visible)
		{
			continue;
		}

		if (!bDryRun)
		{
			if (!bBlueprintTouched)
			{
				WidgetBP.Modify();
				Tree.Modify();
			}
			Widget.Modify();
			Widget.SetVisibility(ESlateVisibility::HitTestInvisible);
		}

		bBlueprintTouched = true;
		FJsonObject Change;
		Change.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		Change.SetStringField("widgetName", Widget.GetName());
		Change.SetStringField("widgetClass", Widget.GetClass().GetName());
		ModifiedWidgets.AddObject(Change);
	}

	if (bBlueprintTouched)
	{
		ModifiedBlueprints += 1;
		if (!bDryRun)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		}
	}
}

Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetNumberField("modifiedWidgetCount", ModifiedWidgets.Num());
Report.SetArrayField("modifiedWidgets", ModifiedWidgets);

UE_LOGFMT(LogAngelscript, Log, "HitTestInvisible batch pass (dryRun={}) targeted {} decorative widgets across {} WidgetBlueprints.", bDryRun, ModifiedWidgets.Num(), ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
