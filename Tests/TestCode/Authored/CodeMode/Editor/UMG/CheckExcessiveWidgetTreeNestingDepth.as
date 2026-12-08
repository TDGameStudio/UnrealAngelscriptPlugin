/**
 * @version v1
 * @summary Audit UWidgetBlueprint::WidgetTree nesting depth across /Game/UI to flag deep hierarchies exceeding twelve Slate layout levels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-excessive-widget-tree-nesting-depth
 */
/**
 * @begin check-excessive-widget-tree-nesting-depth
 * @summary Computes parent-chain depth for every widget in UWidgetBlueprint::WidgetTree and reports assets exceeding recommended nesting limits.
 * @topic CodeMode
 */
const int32 MaxAllowedDepth = 12;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray DeepAssets;
int32 ScannedBlueprints = 0;
int32 GlobalMaxDepth = 0;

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
	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);

	int32 AssetMaxDepth = 0;
	FString DeepestWidgetName = "";
	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UWidget Cursor = AllWidgets[WIdx];
		int32 Depth = 0;
		while (Cursor != nullptr)
		{
			UPanelWidget ParentPanel = Cursor.GetParent();
			if (ParentPanel == nullptr)
			{
				break;
			}
			Depth += 1;
			Cursor = ParentPanel;
		}

		if (Depth > AssetMaxDepth)
		{
			AssetMaxDepth = Depth;
			DeepestWidgetName = AllWidgets[WIdx].GetName();
		}
	}

	if (AssetMaxDepth > GlobalMaxDepth)
	{
		GlobalMaxDepth = AssetMaxDepth;
	}

	if (AssetMaxDepth > MaxAllowedDepth)
	{
		FJsonObject DeepEntry;
		DeepEntry.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		DeepEntry.SetNumberField("maxDepth", AssetMaxDepth);
		DeepEntry.SetNumberField("totalWidgets", AllWidgets.Num());
		DeepEntry.SetStringField("deepestWidget", DeepestWidgetName);
		DeepAssets.AddObject(DeepEntry);
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("maxAllowedDepth", MaxAllowedDepth);
Report.SetNumberField("globalMaxDepth", GlobalMaxDepth);
Report.SetNumberField("deepAssetCount", DeepAssets.Num());
Report.SetArrayField("deepAssets", DeepAssets);

if (DeepAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} WidgetBlueprints exceeding nesting depth {} (peak depth {}).", DeepAssets.Num(), MaxAllowedDepth, GlobalMaxDepth);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} WidgetBlueprints remain within depth limit {} (peak depth {}).", ScannedBlueprints, MaxAllowedDepth, GlobalMaxDepth);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
