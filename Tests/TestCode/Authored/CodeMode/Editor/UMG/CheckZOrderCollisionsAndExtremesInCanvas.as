/**
 * @version v1
 * @summary Audit UCanvasPanel children in UWidgetBlueprint::WidgetTree for extreme ZOrder values and sibling ZOrder collisions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-z-order-collisions-and-extremes-in-canvas
 */
/**
 * @begin check-z-order-collisions-and-extremes-in-canvas
 * @summary Inspects UCanvasPanelSlot ZOrder assignments across WidgetTree canvases to flag extreme ZOrder values and overlapping sibling tiers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray ExtremeZOrders;
FJsonArray CollisionCanvases;
int32 TotalCanvases = 0;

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

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UCanvasPanel Canvas = Cast<UCanvasPanel>(AllWidgets[WIdx]);
		if (Canvas == nullptr)
		{
			continue;
		}

		TotalCanvases += 1;
		int32 ChildCount = Canvas.GetChildrenCount();
		TMap<int32, int32> NonZeroZCounts;

		for (int32 CIdx = 0; CIdx < ChildCount; ++CIdx)
		{
			UWidget Child = Canvas.GetChildAt(CIdx);
			if (Child == nullptr)
			{
				continue;
			}

			UCanvasPanelSlot CanvasSlot = Cast<UCanvasPanelSlot>(Child.Slot);
			if (CanvasSlot == nullptr)
			{
				continue;
			}

			int32 ZOrder = CanvasSlot.GetZOrder();
			if (ZOrder > 1000 || ZOrder < -100)
			{
				FJsonObject Extreme;
				Extreme.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				Extreme.SetStringField("canvasName", Canvas.GetName());
				Extreme.SetStringField("childName", Child.GetName());
				Extreme.SetNumberField("zOrder", ZOrder);
				ExtremeZOrders.AddObject(Extreme);
			}

			if (ZOrder != 0)
			{
				int32 Existing = 0;
				NonZeroZCounts.Find(ZOrder, Existing);
				NonZeroZCounts.Add(ZOrder, Existing + 1);
			}
		}

		for (auto& __Pair : NonZeroZCounts)
		{
			auto ZKey = __Pair.Key;
			auto ZCount = __Pair.Value;
			if (ZCount > 1)
			{
				FJsonObject Collision;
				Collision.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				Collision.SetStringField("canvasName", Canvas.GetName());
				Collision.SetNumberField("collidingZOrder", ZKey);
				Collision.SetNumberField("siblingCount", ZCount);
				CollisionCanvases.AddObject(Collision);
			}
		}
	}
}

Report.SetNumberField("totalCanvases", TotalCanvases);
Report.SetNumberField("extremeZOrderCount", ExtremeZOrders.Num());
Report.SetArrayField("extremeZOrders", ExtremeZOrders);
Report.SetNumberField("zOrderCollisionCount", CollisionCanvases.Num());
Report.SetArrayField("zOrderCollisions", CollisionCanvases);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UCanvasPanels ({} extreme ZOrders, {} non-zero sibling ZOrder collisions).", TotalCanvases, ExtremeZOrders.Num(), CollisionCanvases.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
