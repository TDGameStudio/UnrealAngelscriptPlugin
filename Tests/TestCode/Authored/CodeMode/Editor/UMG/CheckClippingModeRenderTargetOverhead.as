/**
 * @version v1
 * @summary Audit EWidgetClipping settings across UWidgetBlueprint::WidgetTree to flag excessive clipping states that break Slate draw batching.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-clipping-mode-render-target-overhead
 */
/**
 * @begin check-clipping-mode-render-target-overhead
 * @summary Scans UWidget::Clipping modes in WidgetTree to identify leaf widgets using ClipToBoundsAlways or OnDemand clipping unnecessarily.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray AggressiveClippingWidgets;
int32 TotalClippedWidgets = 0;
int32 AlwaysClippedCount = 0;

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
		UWidget Widget = AllWidgets[WIdx];
		if (Widget == nullptr)
		{
			continue;
		}

		EWidgetClipping ClipMode = Widget.Clipping;
		if (ClipMode == EWidgetClipping::Inherit)
		{
			continue;
		}

		TotalClippedWidgets += 1;
		bool bIsAlways = ClipMode == EWidgetClipping::ClipToBoundsAlways;
		if (bIsAlways)
		{
			AlwaysClippedCount += 1;
		}

		bool bIsScrollOrList = Cast<UScrollBox>(Widget) != nullptr || Cast<UListView>(Widget) != nullptr;
		if (!bIsScrollOrList && (bIsAlways || ClipMode == EWidgetClipping::OnDemand))
		{
			FJsonObject Item;
			Item.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Item.SetStringField("widgetName", Widget.GetName());
			Item.SetStringField("widgetClass", Widget.GetClass().GetName());
			Item.SetBoolField("clipToBoundsAlways", bIsAlways);
			AggressiveClippingWidgets.AddObject(Item);
		}
	}
}

Report.SetNumberField("totalClippedWidgets", TotalClippedWidgets);
Report.SetNumberField("clipToBoundsAlwaysCount", AlwaysClippedCount);
Report.SetNumberField("aggressiveClippingCount", AggressiveClippingWidgets.Num());
Report.SetArrayField("aggressiveClippingWidgets", AggressiveClippingWidgets);

UE_LOGFMT(LogAngelscript, Log, "Found {} explicitly clipped widgets ({} non-scroll widgets breaking Slate batching).", TotalClippedWidgets, AggressiveClippingWidgets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
