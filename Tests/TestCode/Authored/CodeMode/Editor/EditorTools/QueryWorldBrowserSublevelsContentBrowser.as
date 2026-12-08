/**
 * @version v1
 * @summary Queries FWorldBrowserModule streaming sublevel states alongside FContentBrowserModule active folder paths and selected assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * query-world-browser-sublevels-and-content-browser-paths
 */
/**
 * @begin query-world-browser-sublevels-and-content-browser-paths
 * @summary Reads sublevel visibility and lock flags from FWorldBrowserModule and active Content Browser paths from FContentBrowserModule.
 * @topic CodeMode
 */
TArray<FWorldBrowserLevelInfo> Sublevels;
WorldBrowserInternals::GetSublevelHierarchy(Sublevels);

FJsonArray SublevelEntries;
int32 LoadedCount = 0;
int32 LockedCount = 0;

for (int32 Idx = 0; Idx < Sublevels.Num(); ++Idx)
{
	FWorldBrowserLevelInfo LevelInfo = Sublevels[Idx];
	if (LevelInfo.bIsLoaded)
	{
		LoadedCount += 1;
	}
	if (LevelInfo.bIsLocked)
	{
		LockedCount += 1;
	}

	FJsonObject Row;
	Row.SetStringField("packageName", LevelInfo.PackageName);
	Row.SetBoolField("isLoaded", LevelInfo.bIsLoaded);
	Row.SetBoolField("isVisible", LevelInfo.bIsVisible);
	Row.SetBoolField("isLocked", LevelInfo.bIsLocked);
	SublevelEntries.AddObject(Row);
}

TArray<FString> SelectedFolders;
ContentBrowser::GetSelectedFolders(SelectedFolders);
TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

FJsonArray FolderList;
for (int32 Idx = 0; Idx < SelectedFolders.Num(); ++Idx)
{
	FolderList.AddString(SelectedFolders[Idx]);
}

FJsonObject Report;
Report.SetNumberField("sublevelCount", Sublevels.Num());
Report.SetNumberField("loadedSublevelCount", LoadedCount);
Report.SetNumberField("lockedSublevelCount", LockedCount);
Report.SetNumberField("selectedContentFolderCount", SelectedFolders.Num());
Report.SetNumberField("selectedContentAssetCount", SelectedAssets.Num());
Report.SetArrayField("sublevels", SublevelEntries);
Report.SetArrayField("selectedFolders", FolderList);

UE_LOGFMT(LogAngelscript, Log, "WorldBrowser: {} sublevels ({} loaded, {} locked); ContentBrowser: {} folders, {} assets selected.", Sublevels.Num(), LoadedCount, LockedCount, SelectedFolders.Num(), SelectedAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
