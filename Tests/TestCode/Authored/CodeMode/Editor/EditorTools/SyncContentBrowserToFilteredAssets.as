/**
 * @version v1
 * @summary Queries AssetRegistry for static meshes matching an environment naming prefix and focuses them in the Content Browser via FContentBrowserModule.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * sync-content-browser-to-filtered-assets
 */
/**
 * @begin sync-content-browser-to-filtered-assets
 * @summary Filters StaticMesh assets under /Game/Environment by prefix SM_ and syncs the Content Browser selection to matching items.
 * @topic CodeMode
 */
TArray<FAssetData> CandidateAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), CandidateAssets, true);

TArray<FAssetData> MatchedAssets;
FJsonArray MatchedPaths;

for (int32 Index = 0; Index < CandidateAssets.Num(); ++Index)
{
	FAssetData Item = CandidateAssets[Index];
	FString AssetName = Item.AssetName.ToString();
	FString ClassName = Item.AssetClassPath.GetAssetName().ToString();

	if (ClassName == "StaticMesh" && AssetName.StartsWith("SM_"))
	{
		MatchedAssets.Add(Item);
		MatchedPaths.AddString(Item.PackageName.ToString());
	}
}

bool bSynced = false;
if (MatchedAssets.Num() > 0)
{
	bSynced = ContentBrowser::SyncBrowserToAssets(MatchedAssets, true);
}
else
{
	UE_LOGFMT(LogAngelscript, Warning, "No StaticMesh assets with prefix SM_ found under /Game/Environment to sync.");
}

FJsonObject Report;
Report.SetNumberField("scannedCount", CandidateAssets.Num());
Report.SetNumberField("matchedCount", MatchedAssets.Num());
Report.SetBoolField("contentBrowserSynced", bSynced);
Report.SetArrayField("syncedPackages", MatchedPaths);

UE_LOGFMT(LogAngelscript, Log, "Synced Content Browser to {} SM_ StaticMesh assets (scanned={}).", MatchedAssets.Num(), CandidateAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
