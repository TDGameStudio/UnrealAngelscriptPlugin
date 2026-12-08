/**
 * @version v1
 * @summary Validate UWidgetBlueprint asset prefixes and variable widget naming conventions across /Game/UI.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-widget-naming-conventions-prefix
 */
/**
 * @begin check-widget-naming-conventions-prefix
 * @summary Checks that WidgetBlueprint assets use WBP_ prefixes and exposed variable widgets follow BTN_, TXT_, IMG_, PB_, and LV_ naming rules.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray AssetPrefixViolations;
FJsonArray WidgetPrefixViolations;
int32 ScannedBlueprints = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	FString AssetName = WidgetBP.GetName();
	if (!AssetName.StartsWith("WBP_"))
	{
		FJsonObject AssetIssue;
		AssetIssue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		AssetIssue.SetStringField("assetName", AssetName);
		AssetIssue.SetStringField("expectedPrefix", "WBP_");
		AssetPrefixViolations.AddObject(AssetIssue);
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
		if (Widget == nullptr || !Widget.bIsVariable)
		{
			continue;
		}

		FString Name = Widget.GetName();
		FString ExpectedPrefix = "";
		if (Cast<UButton>(Widget) != nullptr)
		{
			ExpectedPrefix = "BTN_";
		}
		else if (Cast<UTextBlock>(Widget) != nullptr)
		{
			ExpectedPrefix = "TXT_";
		}
		else if (Cast<UImage>(Widget) != nullptr)
		{
			ExpectedPrefix = "IMG_";
		}
		else if (Cast<UProgressBar>(Widget) != nullptr)
		{
			ExpectedPrefix = "PB_";
		}
		else if (Cast<UListView>(Widget) != nullptr)
		{
			ExpectedPrefix = "LV_";
		}

		if (ExpectedPrefix.Len() > 0 && !Name.StartsWith(ExpectedPrefix))
		{
			FJsonObject WidgetIssue;
			WidgetIssue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			WidgetIssue.SetStringField("widgetName", Name);
			WidgetIssue.SetStringField("widgetClass", Widget.GetClass().GetName());
			WidgetIssue.SetStringField("expectedPrefix", ExpectedPrefix);
			WidgetPrefixViolations.AddObject(WidgetIssue);
		}
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("assetPrefixViolationCount", AssetPrefixViolations.Num());
Report.SetArrayField("assetPrefixViolations", AssetPrefixViolations);
Report.SetNumberField("widgetPrefixViolationCount", WidgetPrefixViolations.Num());
Report.SetArrayField("widgetPrefixViolations", WidgetPrefixViolations);

UE_LOGFMT(LogAngelscript, Log, "Naming audit scanned {} WidgetBlueprints ({} asset violations, {} widget violations).", ScannedBlueprints, AssetPrefixViolations.Num(), WidgetPrefixViolations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
