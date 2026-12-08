/**
 * @version v1
 * @summary Detects interactive widget style brushes configured to draw without a valid texture or material resource.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * detect-broken-or-missing-brush-resources
 */
/**
 * @begin detect-broken-or-missing-brush-resources
 * @summary Detects interactive widget style brushes configured to draw without a valid texture or material resource.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray MissingBrushResources;
int32 ButtonsInspected = 0;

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
		UButton Btn = Cast<UButton>(Widgets[w]);
		if (Btn == nullptr)
		{
			continue;
		}

		ButtonsInspected++;
		const FButtonStyle& Style = Btn.GetStyle();
		TArray<FString> BrokenStates;

		if (Style.Normal.DrawAs != ESlateBrushDrawType::NoDrawType && Style.Normal.GetResourceObject() == nullptr)
		{
			BrokenStates.Add("Normal");
		}
		if (Style.Hovered.DrawAs != ESlateBrushDrawType::NoDrawType && Style.Hovered.GetResourceObject() == nullptr)
		{
			BrokenStates.Add("Hovered");
		}
		if (Style.Pressed.DrawAs != ESlateBrushDrawType::NoDrawType && Style.Pressed.GetResourceObject() == nullptr)
		{
			BrokenStates.Add("Pressed");
		}
		if (Style.Disabled.DrawAs != ESlateBrushDrawType::NoDrawType && Style.Disabled.GetResourceObject() == nullptr)
		{
			BrokenStates.Add("Disabled");
		}

		if (BrokenStates.Num() > 0)
		{
			FJsonArray StateList;
			for (int32 s = 0; s < BrokenStates.Num(); ++s)
			{
				StateList.AddString(BrokenStates[s]);
			}

			FJsonObject Entry;
			Entry.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
			Entry.SetStringField("buttonName", Btn.GetName());
			Entry.SetArrayField("missingResourceStates", StateList);
			MissingBrushResources.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("buttonsInspected", ButtonsInspected);
Report.SetNumberField("brokenButtonCount", MissingBrushResources.Num());
Report.SetArrayField("brokenButtons", MissingBrushResources);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Inspected {} UButton styles; found {} buttons with missing brush resources.", ButtonsInspected, MissingBrushResources.Num());
/** @end */
