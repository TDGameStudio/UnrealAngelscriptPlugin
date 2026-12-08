/**
 * @version v1
 * @summary Audits WidgetBlueprints for per-frame UMG property delegate bindings that cause Slate tick and paint overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-widget-animation-and-binding-tick-cost
 */
/**
 * @begin check-widget-animation-and-binding-tick-cost
 * @summary Audits WidgetBlueprints for per-frame UMG property delegate bindings that cause Slate tick and paint overhead.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

FJsonArray HotWidgets;
int32 TotalBindings = 0;
int32 BlueprintsScanned = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	BlueprintsScanned++;
	FString AssetPath = WidgetAssets[i].GetSoftObjectPath().ToString();
	TArray<FString> PropertyBindings;
	UMGAudit::GetPropertyBindings(AssetPath, PropertyBindings);
	TotalBindings += PropertyBindings.Num();

	if (PropertyBindings.Num() > 0)
	{
		FJsonArray BindingList;
		for (int32 b = 0; b < PropertyBindings.Num(); ++b)
		{
			BindingList.AddString(PropertyBindings[b]);
		}

		FJsonObject Entry;
		Entry.SetStringField("asset", WidgetAssets[i].PackageName.ToString());
		Entry.SetNumberField("perFrameBindingCount", PropertyBindings.Num());
		Entry.SetBoolField("isHighRiskHUD", AssetPath.Contains("/HUD/"));
		Entry.SetArrayField("bindings", BindingList);
		HotWidgets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("blueprintsScanned", BlueprintsScanned);
Report.SetNumberField("totalPerFrameBindings", TotalBindings);
Report.SetNumberField("widgetsWithBindings", HotWidgets.Num());
Report.SetArrayField("hotWidgets", HotWidgets);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Scanned {} WidgetBlueprints; found {} per-frame property bindings across {} widgets.", BlueprintsScanned, TotalBindings, HotWidgets.Num());
/** @end */
