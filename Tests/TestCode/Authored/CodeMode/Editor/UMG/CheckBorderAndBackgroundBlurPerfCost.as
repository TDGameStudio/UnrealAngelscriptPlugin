/**
 * @version v1
 * @summary Audit UBackgroundBlur widgets in UWidgetBlueprint::WidgetTree for excessive blur strength and multiple overlapping blur passes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-border-and-background-blur-perf-cost
 */
/**
 * @begin check-border-and-background-blur-perf-cost
 * @summary Scans WidgetBlueprints for UBackgroundBlur instances exceeding GPU blur radius budgets or stacking multiple blurs in a single tree.
 * @topic CodeMode
 */
const float32 MaxBlurStrength = 15.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray HighCostBlurs;
FJsonArray MultiBlurBlueprints;
int32 TotalBlurWidgets = 0;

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
	int32 BlursInAsset = 0;

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UBackgroundBlur BlurWidget = Cast<UBackgroundBlur>(AllWidgets[WIdx]);
		if (BlurWidget == nullptr)
		{
			continue;
		}

		TotalBlurWidgets += 1;
		BlursInAsset += 1;

		if (BlurWidget.BlurStrength > MaxBlurStrength || !BlurWidget.bOverrideAutoRadiusCalculation)
		{
			FJsonObject Item;
			Item.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Item.SetStringField("widgetName", BlurWidget.GetName());
			Item.SetNumberField("blurStrength", BlurWidget.BlurStrength);
			Item.SetBoolField("usesAutoRadius", !BlurWidget.bOverrideAutoRadiusCalculation);
			HighCostBlurs.AddObject(Item);
		}
	}

	if (BlursInAsset > 1)
	{
		FJsonObject MultiItem;
		MultiItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		MultiItem.SetNumberField("blurWidgetCount", BlursInAsset);
		MultiBlurBlueprints.AddObject(MultiItem);
	}
}

Report.SetNumberField("totalBlurWidgets", TotalBlurWidgets);
Report.SetNumberField("highCostBlurCount", HighCostBlurs.Num());
Report.SetArrayField("highCostBlurs", HighCostBlurs);
Report.SetNumberField("multiBlurBlueprintCount", MultiBlurBlueprints.Num());
Report.SetArrayField("multiBlurBlueprints", MultiBlurBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UBackgroundBlur widgets ({} high-cost configurations, {} multi-blur assets).", TotalBlurWidgets, HighCostBlurs.Num(), MultiBlurBlueprints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
