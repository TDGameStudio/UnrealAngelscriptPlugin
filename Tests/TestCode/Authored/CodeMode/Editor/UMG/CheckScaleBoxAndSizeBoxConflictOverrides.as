/**
 * @version v1
 * @summary Audit USizeBox and UScaleBox widgets in UWidgetBlueprint::WidgetTree for invalid dimension overrides and conflicting min/max bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-scale-box-and-size-box-conflict-overrides
 */
/**
 * @begin check-scale-box-and-size-box-conflict-overrides
 * @summary Checks USizeBox width/height overrides and min/max constraints alongside UScaleBox stretch settings to catch layout collapse.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray SizeBoxConflicts;
FJsonArray EmptyScaleBoxes;
int32 TotalSizeBoxes = 0;
int32 TotalScaleBoxes = 0;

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
		USizeBox SizeBox = Cast<USizeBox>(AllWidgets[WIdx]);
		if (SizeBox != nullptr)
		{
			TotalSizeBoxes += 1;
			bool bZeroOverride = (SizeBox.bOverride_WidthOverride && SizeBox.WidthOverride <= 0.0f)
				|| (SizeBox.bOverride_HeightOverride && SizeBox.HeightOverride <= 0.0f);
			bool bInvertedWidth = SizeBox.bOverride_MinDesiredWidth && SizeBox.bOverride_MaxDesiredWidth
				&& SizeBox.MinDesiredWidth > SizeBox.MaxDesiredWidth;
			bool bInvertedHeight = SizeBox.bOverride_MinDesiredHeight && SizeBox.bOverride_MaxDesiredHeight
				&& SizeBox.MinDesiredHeight > SizeBox.MaxDesiredHeight;

			if (bZeroOverride || bInvertedWidth || bInvertedHeight)
			{
				FJsonObject Issue;
				Issue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				Issue.SetStringField("sizeBoxName", SizeBox.GetName());
				Issue.SetBoolField("zeroOrNegativeOverride", bZeroOverride);
				Issue.SetBoolField("invertedWidthBounds", bInvertedWidth);
				Issue.SetBoolField("invertedHeightBounds", bInvertedHeight);
				SizeBoxConflicts.AddObject(Issue);
			}
		}

		UScaleBox ScaleBox = Cast<UScaleBox>(AllWidgets[WIdx]);
		if (ScaleBox != nullptr)
		{
			TotalScaleBoxes += 1;
			if (ScaleBox.GetChildrenCount() == 0)
			{
				FJsonObject EmptyItem;
				EmptyItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				EmptyItem.SetStringField("scaleBoxName", ScaleBox.GetName());
				EmptyScaleBoxes.AddObject(EmptyItem);
			}
		}
	}
}

Report.SetNumberField("totalSizeBoxes", TotalSizeBoxes);
Report.SetNumberField("totalScaleBoxes", TotalScaleBoxes);
Report.SetNumberField("sizeBoxConflictCount", SizeBoxConflicts.Num());
Report.SetArrayField("sizeBoxConflicts", SizeBoxConflicts);
Report.SetNumberField("emptyScaleBoxCount", EmptyScaleBoxes.Num());
Report.SetArrayField("emptyScaleBoxes", EmptyScaleBoxes);

UE_LOGFMT(LogAngelscript, Log, "Audited {} USizeBox and {} UScaleBox widgets ({} SizeBox conflicts, {} empty ScaleBoxes).", TotalSizeBoxes, TotalScaleBoxes, SizeBoxConflicts.Num(), EmptyScaleBoxes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
