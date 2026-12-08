/**
 * @version v1
 * @summary Audits ScaleBox and SizeBox constraints around dynamic player labels to prevent unbounded UI layout expansion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-scale-box-and-size-box-overflow-guards
 */
/**
 * @begin check-scale-box-and-size-box-overflow-guards
 * @summary Audits ScaleBox and SizeBox constraints around dynamic player labels to prevent unbounded UI layout expansion.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray UnguardedBoxes;
int32 ScaleBoxesChecked = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(WidgetAssets[i].GetSoftObjectPath().ToString(), Widgets);

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		UScaleBox ScaleBox = Cast<UScaleBox>(Widgets[w]);
		if (ScaleBox == nullptr)
		{
			continue;
		}

		ScaleBoxesChecked++;
		bool bDistortsAspect = ScaleBox.Stretch == EStretch::Fill;
		bool bUpscaleUnbounded = ScaleBox.StretchDirection == EStretchDirection::Both && ScaleBox.Stretch == EStretch::ScaleToFit;
		USizeBox ParentSize = Cast<USizeBox>(ScaleBox.GetParent());
		bool bMissingMaxWidthGuard = ParentSize == nullptr || (!ParentSize.bOverride_MaxDesiredWidth && !ParentSize.bOverride_WidthOverride);

		if (bDistortsAspect || (bUpscaleUnbounded && bMissingMaxWidthGuard))
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("scaleBox", ScaleBox.GetName());
			Issue.SetBoolField("distortsAspectRatio", bDistortsAspect);
			Issue.SetBoolField("missingMaxWidthGuard", bMissingMaxWidthGuard);
			UnguardedBoxes.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scaleBoxesChecked", ScaleBoxesChecked);
Report.SetNumberField("unguardedCount", UnguardedBoxes.Num());
Report.SetArrayField("unguardedScaleBoxes", UnguardedBoxes);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} UScaleBox containers; flagged {} aspect-distortion or unbounded overflow risks.", ScaleBoxesChecked, UnguardedBoxes.Num());
/** @end */
