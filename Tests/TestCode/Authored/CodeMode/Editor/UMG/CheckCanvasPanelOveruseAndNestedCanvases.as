/**
 * @version v1
 * @summary Audit UWidgetBlueprint::WidgetTree for nested UCanvasPanel containers and redundant single-child UCanvasPanel wrappers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-canvas-panel-overuse-and-nested-canvases
 */
/**
 * @begin check-canvas-panel-overuse-and-nested-canvases
 * @summary Detects nested UCanvasPanel hierarchies and single-child canvas panels in WidgetTree that incur unnecessary Slate layout cost.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray NestedCanvases;
FJsonArray SingleChildCanvases;
int32 ScannedBlueprints = 0;
int32 TotalCanvasPanels = 0;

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

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UCanvasPanel Canvas = Cast<UCanvasPanel>(AllWidgets[WIdx]);
		if (Canvas == nullptr)
		{
			continue;
		}

		TotalCanvasPanels += 1;
		if (Canvas.GetChildrenCount() <= 1)
		{
			FJsonObject SingleItem;
			SingleItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			SingleItem.SetStringField("canvasName", Canvas.GetName());
			SingleItem.SetNumberField("childCount", Canvas.GetChildrenCount());
			SingleChildCanvases.AddObject(SingleItem);
		}

		UPanelWidget Ancestor = Canvas.GetParent();
		while (Ancestor != nullptr)
		{
			if (Cast<UCanvasPanel>(Ancestor) != nullptr)
			{
				FJsonObject NestedItem;
				NestedItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				NestedItem.SetStringField("childCanvas", Canvas.GetName());
				NestedItem.SetStringField("ancestorCanvas", Ancestor.GetName());
				NestedCanvases.AddObject(NestedItem);
				break;
			}
			Ancestor = Ancestor.GetParent();
		}
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("totalCanvasPanels", TotalCanvasPanels);
Report.SetNumberField("nestedCanvasCount", NestedCanvases.Num());
Report.SetArrayField("nestedCanvases", NestedCanvases);
Report.SetNumberField("singleChildCanvasCount", SingleChildCanvases.Num());
Report.SetArrayField("singleChildCanvases", SingleChildCanvases);

UE_LOGFMT(LogAngelscript, Warning, "Scanned {} UCanvasPanels: found {} nested canvases and {} single-child canvases.", TotalCanvasPanels, NestedCanvases.Num(), SingleChildCanvases.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
