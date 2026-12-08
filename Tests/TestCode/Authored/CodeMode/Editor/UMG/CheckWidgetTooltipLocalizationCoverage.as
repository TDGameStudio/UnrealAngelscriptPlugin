/**
 * @version v1
 * @summary Audits interactive widget ToolTipText properties via FTextInspector to verify StringTable localization coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-widget-tooltip-localization-coverage
 */
/**
 * @begin check-widget-tooltip-localization-coverage
 * @summary Audits interactive widget ToolTipText properties via FTextInspector to verify StringTable localization coverage.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray UnlocalizedTooltips;
int32 TooltipsChecked = 0;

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
		UWidget Widget = Widgets[w];
		if (Widget == nullptr)
		{
			continue;
		}

		const FText& Tip = Widget.ToolTipText;
		if (Tip.IsEmpty())
		{
			continue;
		}

		TooltipsChecked++;
		bool bFromTable = FTextInspector::IsFromStringTable(Tip);
		bool bGatherable = FTextInspector::ShouldGatherForLocalization(Tip);

		if (!bFromTable || !bGatherable)
		{
			FJsonObject Issue;
			Issue.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Issue.SetStringField("widget", Widget.GetName());
			Issue.SetStringField("widgetClass", Widget.GetClass().GetName());
			Issue.SetStringField("tooltipPreview", Tip.ToString().Left(64));
			Issue.SetBoolField("isFromStringTable", bFromTable);
			Issue.SetBoolField("shouldGather", bGatherable);
			UnlocalizedTooltips.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("tooltipsChecked", TooltipsChecked);
Report.SetNumberField("unlocalizedTooltipCount", UnlocalizedTooltips.Num());
Report.SetArrayField("unlocalizedTooltips", UnlocalizedTooltips);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Audited {} non-empty widget tooltips; found {} unlocalized entries.", TooltipsChecked, UnlocalizedTooltips.Num());
/** @end */
