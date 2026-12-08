/**
 * @version v1
 * @summary Validate naming prefixes for assets currently selected in the Content Browser and report per-selection compliance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-selected-content-browser-asset-naming
 */
/**
 * @begin check-selected-content-browser-asset-naming
 * @summary Read ContentBrowser::GetSelectedAssets and validate each selected asset's prefix against its Unreal asset class.
 * @topic CodeMode
 */
TArray<FString> SelectedAssetPaths = CodeMode::Editor::GetSelectedAssets();
TArray<FAssetData> SelectedAssets;
for (int32 SelIdx = 0; SelIdx < SelectedAssetPaths.Num(); ++SelIdx)
{
	FAssetData SelData = IAssetRegistry::GetAssetByObjectPath(FSoftObjectPath(SelectedAssetPaths[SelIdx]));
	if (SelData.PackageName != NAME_None)
	{
		SelectedAssets.Add(SelData);
	}
}
if (SelectedAssets.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No assets are currently selected in the Content Browser.");
}

FJsonArray Violations;
int32 CompliantCount = 0;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FAssetData Asset = SelectedAssets[Index];
	FString ClassPathStr = Asset.AssetClassPath.ToString();
	FString ClassName = ClassPathStr;
	int32 DotIdx = ClassPathStr.Find(".", ESearchCase::IgnoreCase, ESearchDir::FromEnd);
	if (DotIdx >= 0) { ClassName = ClassPathStr.Mid(DotIdx + 1); }
	FString AssetName = FString::Format("{}", Asset.AssetName);
	FString ExpectedPrefix = "";

	if (ClassName == "StaticMesh")
	{
		ExpectedPrefix = "SM_";
	}
	else if (ClassName == "SkeletalMesh")
	{
		ExpectedPrefix = "SK_";
	}
	else if (ClassName == "Texture2D")
	{
		ExpectedPrefix = "T_";
	}
	else if (ClassName == "Material")
	{
		ExpectedPrefix = "M_";
	}
	else if (ClassName == "MaterialInstanceConstant")
	{
		ExpectedPrefix = "MI_";
	}
	else if (ClassName == "Blueprint")
	{
		ExpectedPrefix = "BP_";
	}
	else if (ClassName == "WidgetBlueprint")
	{
		ExpectedPrefix = "WBP_";
	}

	if (ExpectedPrefix.IsEmpty() || AssetName.StartsWith(ExpectedPrefix))
	{
		CompliantCount += 1;
	}
	else
	{
		FJsonObject Item;
		Item.SetStringField("objectPath", Asset.GetObjectPathString());
		Item.SetStringField("assetClass", ClassName);
		Item.SetStringField("expectedPrefix", ExpectedPrefix);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("selectedCount", SelectedAssets.Num());
Report.SetNumberField("compliantCount", CompliantCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Checked {} Content Browser selection(s): {} compliant, {} non-compliant.", SelectedAssets.Num(), CompliantCount, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
