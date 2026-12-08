/**
 * @version v1
 * @summary Audits fixed-width SizeBox text containers for German and Russian localization expansion clipping risk.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-localization-expansion-headroom
 */
/**
 * @begin check-localization-expansion-headroom
 * @summary Audits fixed-width SizeBox text containers for German and Russian localization expansion clipping risk.
 * @topic CodeMode
 */
const float32 ExpansionFactor = 1.40f;
const float32 AvgGlyphWidthRatio = 0.58f;

TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray OverflowRisks;
int32 FixedContainersChecked = 0;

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
		UTextBlock Txt = Cast<UTextBlock>(Widgets[w]);
		if (Txt == nullptr)
		{
			continue;
		}

		USizeBox ParentSizeBox = Cast<USizeBox>(Txt.GetParent());
		if (ParentSizeBox == nullptr || !ParentSizeBox.bOverride_WidthOverride)
		{
			continue;
		}

		FixedContainersChecked++;
		FString SourceText = Txt.GetText().ToString();
		float32 FontSize = float32(Txt.GetFont().Size);
		float32 EstimatedExpandedWidth = float32(SourceText.Len()) * FontSize * AvgGlyphWidthRatio * ExpansionFactor;
		float32 AvailableWidth = ParentSizeBox.WidthOverride;

		if (EstimatedExpandedWidth > AvailableWidth && !Txt.GetAutoWrapText())
		{
			FJsonObject Risk;
			Risk.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Risk.SetStringField("widget", Txt.GetName());
			Risk.SetStringField("sizeBox", ParentSizeBox.GetName());
			Risk.SetNumberField("availableWidth", AvailableWidth);
			Risk.SetNumberField("estimatedExpandedWidth", EstimatedExpandedWidth);
			Risk.SetNumberField("charCount", SourceText.Len());
			OverflowRisks.AddObject(Risk);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("fixedTextContainersChecked", FixedContainersChecked);
Report.SetNumberField("overflowRiskCount", OverflowRisks.Num());
Report.SetArrayField("overflowRisks", OverflowRisks);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} fixed-width text containers; flagged {} localization overflow risks.", FixedContainersChecked, OverflowRisks.Num());
/** @end */
