/**
 * @version v1
 * @summary Detects hardcoded FSlateFontInfo point sizes that deviate from the approved UI typographic scale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-hardcoded-font-sizes-outside-scale
 */
/**
 * @begin detect-hardcoded-font-sizes-outside-scale
 * @summary Detects hardcoded FSlateFontInfo point sizes that deviate from the approved UI typographic scale.
 * @topic CodeMode
 */
TArray<int32> AllowedSizes;
AllowedSizes.Add(12);
AllowedSizes.Add(14);
AllowedSizes.Add(16);
AllowedSizes.Add(20);
AllowedSizes.Add(24);
AllowedSizes.Add(32);
AllowedSizes.Add(48);

TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray OffScaleItems;
int32 TotalChecked = 0;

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
		UTextBlock TextBlock = Cast<UTextBlock>(Widgets[w]);
		if (TextBlock == nullptr)
		{
			continue;
		}

		TotalChecked++;
		FSlateFontInfo FontInfo = TextBlock.GetFont();
		int32 PointSize = int32(FontInfo.Size);
		bool bOnScale = AllowedSizes.Contains(PointSize);
		bool bExcessiveOutline = FontInfo.OutlineSettings.OutlineSize > 4;

		if (!bOnScale || bExcessiveOutline)
		{
			FJsonObject Item;
			Item.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Item.SetStringField("widget", TextBlock.GetName());
			Item.SetNumberField("fontSize", PointSize);
			Item.SetNumberField("outlineSize", FontInfo.OutlineSettings.OutlineSize);
			Item.SetBoolField("offTypographicScale", !bOnScale);
			Item.SetBoolField("excessiveOutline", bExcessiveOutline);
			OffScaleItems.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedTextBlocks", TotalChecked);
Report.SetNumberField("violationCount", OffScaleItems.Num());
Report.SetArrayField("violations", OffScaleItems);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} TextBlocks against typographic scale; flagged {} sizing or outline anomalies.", TotalChecked, OffScaleItems.Num());
/** @end */
