/**
 * @version v1
 * @summary Detect stray assets saved directly in the /Game root folder instead of organized module subdirectories.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * audit-root-content-folder-stray-assets
 */
/**
 * @begin audit-root-content-folder-stray-assets
 * @summary Perform a non-recursive GetAssetsByPath query on /Game to catch assets saved directly at the content root.
 * @topic CodeMode
 */
TArray<FAssetData> RootAssets;
AssetRegistry::GetAssetsByPath(n"/Game", RootAssets, false, true);

FJsonArray StrayAssets;
for (int32 Index = 0; Index < RootAssets.Num(); ++Index)
{
	FAssetData Asset = RootAssets[Index];
	FJsonObject Entry;
	Entry.SetStringField("assetName", f"{Asset.AssetName}");
	Entry.SetStringField("objectPath", Asset.GetObjectPathString());
	Entry.SetStringField("assetClass", f"{Asset.AssetClassPath}");
	StrayAssets.AddObject(Entry);
	Warning(f"Stray asset found in /Game root: {Asset.GetObjectPathString()}");
}

FJsonObject Report;
Report.SetStringField("checkedPath", "/Game");
Report.SetBoolField("isRootClean", StrayAssets.Num() == 0);
Report.SetNumberField("strayAssetCount", StrayAssets.Num());
Report.SetArrayField("strayAssets", StrayAssets);

Log(f"Root content folder check found {StrayAssets.Num()} stray asset(s) directly in /Game.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
