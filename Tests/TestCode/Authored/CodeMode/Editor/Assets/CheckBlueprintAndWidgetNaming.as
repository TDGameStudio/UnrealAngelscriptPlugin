/**
 * @version v1
 * @summary Audit Blueprint (BP_, BPI_, BFL_, AC_) and WidgetBlueprint (WBP_) naming prefixes under /Game/Blueprints and /Game/UI.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-blueprint-and-widget-naming
 */
/**
 * @begin check-blueprint-and-widget-naming
 * @summary Verify Blueprint and WidgetBlueprint prefixes in /Game/Blueprints and /Game/UI and report non-conforming assets.
 * @topic CodeMode
 */
FTopLevelAssetPath BpClassPath("/Script/Engine.Blueprint");
FTopLevelAssetPath WbpClassPath("/Script/UMGEditor.WidgetBlueprint");

FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(FName("/Game/Blueprints"));
Filter.PackagePaths.Add(FName("/Game/UI"));
Filter.ClassPaths.Add(BpClassPath);
Filter.ClassPaths.Add(WbpClassPath);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssets(Filter, Assets, true);

FJsonArray BadBlueprints;
FJsonArray BadWidgets;
int32 CompliantCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	FString Name = FString::Format("{}", Asset.AssetName);

	if (Asset.AssetClassPath == WbpClassPath)
	{
		if (Name.StartsWith("WBP_"))
		{
			CompliantCount += 1;
		}
		else
		{
			BadWidgets.AddString(Asset.GetObjectPathString());
		}
	}
	else
	{
		bool bValidBp = Name.StartsWith("BP_") || Name.StartsWith("BPI_") || Name.StartsWith("BFL_") || Name.StartsWith("AC_") || Name.StartsWith("GM_") || Name.StartsWith("PC_");
		if (bValidBp)
		{
			CompliantCount += 1;
		}
		else
		{
			BadBlueprints.AddString(Asset.GetObjectPathString());
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("compliantCount", CompliantCount);
Report.SetNumberField("badBlueprintCount", BadBlueprints.Num());
Report.SetNumberField("badWidgetCount", BadWidgets.Num());
Report.SetArrayField("badBlueprints", BadBlueprints);
Report.SetArrayField("badWidgets", BadWidgets);

UE_LOGFMT(LogAngelscript, Log, "Blueprint/Widget naming audit finished: {} Blueprint and {} Widget violations.", BadBlueprints.Num(), BadWidgets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
