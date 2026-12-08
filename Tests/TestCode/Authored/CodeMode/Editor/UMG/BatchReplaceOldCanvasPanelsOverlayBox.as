/**
 * @version v1
 * @summary Batch replaces single-child or full-stretch leaf UCanvasPanel containers with lightweight UOverlay panels to cut Slate layout cost.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * batch-replace-deprecated-canvas-panels-with-overlay-and-box
 */
/**
 * @begin batch-replace-deprecated-canvas-panels-with-overlay-and-box
 * @summary Finds leaf UCanvasPanel containers whose children are full-stretch and replaces them with UOverlay widgets inside UWidgetBlueprint trees.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI/Widgets"), Assets, true);

int32 ReplacedCanvases = 0;
int32 ModifiedWidgetBPs = 0;
FJsonArray ReplacementLog;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Asset.GetAsset());
	if (WidgetBP == nullptr || WidgetBP.WidgetTree == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	WidgetBP.WidgetTree.GetAllWidgets(AllWidgets);
	int32 ReplacedInAsset = 0;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UCanvasPanel Canvas = Cast<UCanvasPanel>(AllWidgets[WIdx]);
		if (Canvas == nullptr || Canvas.GetChildrenCount() == 0 || Canvas.GetChildrenCount() > 2)
		{
			continue;
		}

		UPanelWidget ParentPanel = Canvas.GetParent();
		if (ParentPanel == nullptr)
		{
			continue;
		}

		bool bAllChildrenFullStretch = true;
		for (int32 CIdx = 0; CIdx < Canvas.GetChildrenCount(); ++CIdx)
		{
			UCanvasPanelSlot ChildSlot = Cast<UCanvasPanelSlot>(Canvas.GetChildAt(CIdx).Slot);
			if (ChildSlot == nullptr)
			{
				bAllChildrenFullStretch = false;
				break;
			}
			FAnchors A = ChildSlot.GetAnchors();
			if (A.Minimum.X > 0.01f || A.Minimum.Y > 0.01f || A.Maximum.X < 0.99f || A.Maximum.Y < 0.99f)
			{
				bAllChildrenFullStretch = false;
				break;
			}
		}

		if (!bAllChildrenFullStretch)
		{
			continue;
		}

		WidgetBP.Modify();
		WidgetBP.WidgetTree.Modify();
		ParentPanel.Modify();

		FName OrigName = Canvas.GetFName();
		int32 ParentIdx = ParentPanel.GetChildIndex(Canvas);
		TArray<UWidget> ChildrenToMove;
		for (int32 CIdx = 0; CIdx < Canvas.GetChildrenCount(); ++CIdx)
		{
			ChildrenToMove.Add(Canvas.GetChildAt(CIdx));
		}

		Canvas.Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors);
		UOverlay ReplacementOverlay = Cast<UOverlay>(WidgetBP.WidgetTree.ConstructWidget(UOverlay::StaticClass(), OrigName));

		for (int32 MIdx = 0; MIdx < ChildrenToMove.Num(); ++MIdx)
		{
			UOverlaySlot OverlaySlot = ReplacementOverlay.AddChildToOverlay(ChildrenToMove[MIdx]);
			if (OverlaySlot != nullptr)
			{
				OverlaySlot.SetHorizontalAlignment(EHorizontalAlignment::HAlign_Fill);
				OverlaySlot.SetVerticalAlignment(EVerticalAlignment::VAlign_Fill);
			}
		}

		ParentPanel.ReplaceChildAt(ParentIdx, ReplacementOverlay);
		WidgetBP.WidgetTree.RemoveWidget(Canvas);
		ReplacedInAsset += 1;
		ReplacedCanvases += 1;

		FJsonObject Item;
		Item.SetStringField("widgetBlueprint", Asset.PackageName.ToString());
		Item.SetStringField("replacedCanvasName", OrigName.ToString());
		Item.SetNumberField("migratedChildren", ChildrenToMove.Num());
		ReplacementLog.AddObject(Item);
	}

	if (ReplacedInAsset > 0)
	{
		ModifiedWidgetBPs += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(WidgetBP);
		FKismetEditorUtilities::CompileBlueprint(WidgetBP);
	}
}

FJsonObject Report;
Report.SetNumberField("replacedCanvases", ReplacedCanvases);
Report.SetNumberField("modifiedWidgetBPs", ModifiedWidgetBPs);
Report.SetArrayField("replacements", ReplacementLog);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} redundant full-stretch UCanvasPanels with UOverlay across {} WidgetBlueprints.", ReplacedCanvases, ModifiedWidgetBPs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
