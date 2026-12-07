/**
 * @version v1
 * @summary Generate an asset class census across /Game grouped by top-level content module and asset class name for technical art dashboards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * build-asset-class-census-by-top-folder
 */
/**
 * @begin build-asset-class-census-by-top-folder
 * @summary Scan /Game via IAssetRegistry::GetAssetsByPath and tally asset counts by top-level folder and by AssetClassPath.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(n"/Game", AllAssets, true, true);

TMap<FString, int32> CountsByFolder;
TMap<FString, int32> CountsByClass;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString PkgPath = f"{Asset.PackagePath}";
	TArray<FString> Segments;
	PkgPath.ParseIntoArray(Segments, "/", true);
	FString TopFolder = Segments.Num() >= 2 ? f"/Game/{Segments[1]}" : "/Game";

	int32 FolderTotal = 0;
	CountsByFolder.Find(TopFolder, FolderTotal);
	CountsByFolder.Add(TopFolder, FolderTotal + 1);

	FString ClassName = Asset.AssetClassPath.ToString();
	int32 ClassTotal = 0;
	CountsByClass.Find(ClassName, ClassTotal);
	CountsByClass.Add(ClassName, ClassTotal + 1);
}

FJsonObject FolderJson;
TArray<FString> CountsByFolder_Keys;
CountsByFolder.GetKeys(CountsByFolder_Keys);
for (int32 CountsByFolder_Idx = 0; CountsByFolder_Idx < CountsByFolder_Keys.Num(); ++CountsByFolder_Idx)
{
	FString MapKey = CountsByFolder_Keys[CountsByFolder_Idx];
	int32 MapValue = 0;
	CountsByFolder.Find(MapKey, MapValue);
	FolderJson.SetNumberField(MapKey, MapValue);
}

FJsonObject ClassJson;
TArray<FString> CountsByClass_Keys;
CountsByClass.GetKeys(CountsByClass_Keys);
for (int32 CountsByClass_Idx = 0; CountsByClass_Idx < CountsByClass_Keys.Num(); ++CountsByClass_Idx)
{
	FString MapKey = CountsByClass_Keys[CountsByClass_Idx];
	int32 MapValue = 0;
	CountsByClass.Find(MapKey, MapValue);
	ClassJson.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("totalGameAssets", AllAssets.Num());
Report.SetNumberField("topLevelFolderCount", CountsByFolder.Num());
Report.SetNumberField("distinctClassCount", CountsByClass.Num());
Report.SetObjectField("byTopFolder", FolderJson);
Report.SetObjectField("byAssetClass", ClassJson);

Log(f"Asset census tallied {AllAssets.Num()} assets across {CountsByFolder.Num()} folders and {CountsByClass.Num()} classes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
