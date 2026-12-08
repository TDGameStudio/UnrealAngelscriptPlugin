/**
 * @version v1
 * @summary Audit UWidgetBlueprint::WidgetTree for bIsVariable bloat on widgets that are never referenced by any Blueprint graph node.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 * @topic Cap:BPGraph
 *
 * check-widget-is-variable-bloat
 */
/**
 * @begin check-widget-is-variable-bloat
 * @summary Cross-references WidgetTree widgets marked bIsVariable against Blueprint variable references to flag unused UObject property overhead.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray UnusedVariables;
int32 ScannedBlueprints = 0;
int32 TotalVariableWidgets = 0;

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

	ScannedBlueprints += 1;
	TArray<FName> UnusedGraphVars = BlueprintAudit::GetUnusedVariables(WidgetBP);
	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Widget = AllWidgets[WIdx];
		if (Widget == nullptr || !Widget.bIsVariable)
		{
			continue;
		}

		TotalVariableWidgets += 1;
		FName WidgetFName = Widget.GetFName();
		if (UnusedGraphVars.Contains(WidgetFName))
		{
			FJsonObject Item;
			Item.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Item.SetStringField("widgetName", Widget.GetName());
			Item.SetStringField("widgetClass", Widget.GetClass().GetName());
			UnusedVariables.AddObject(Item);
		}
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("totalVariableWidgets", TotalVariableWidgets);
Report.SetNumberField("unusedVariableWidgetCount", UnusedVariables.Num());
Report.SetArrayField("unusedVariableWidgets", UnusedVariables);

if (UnusedVariables.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Identified {} unused bIsVariable widgets out of {} variable widgets across {} assets.", UnusedVariables.Num(), TotalVariableWidgets, ScannedBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} bIsVariable widgets across {} WidgetBlueprints are actively referenced.", TotalVariableWidgets, ScannedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
