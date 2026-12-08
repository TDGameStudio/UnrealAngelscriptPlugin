/**
 * @version v1
 * @summary Scan /Game/Art against SourceControl::GetFileState to find local untracked .uasset files missing from version control.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-source-control-untracked-content-assets
 */
/**
 * @begin check-source-control-untracked-content-assets
 * @summary Check every on-disk asset under /Game/Art via SourceControl::GetFileState and flag untracked or conflicted files.
 * @topic CodeMode
 */
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtAssets, true, true);

FJsonArray UntrackedAssets;
FJsonArray ConflictedAssets;
int32 TrackedCount = 0;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	FAssetData Asset = ArtAssets[Index];
	FString PkgStr = FString::Format("{}", Asset.PackageName);
	FString State = SourceControl::GetFileState(PkgStr);

	if (State == "NotInDepot" || State == "Untracked")
	{
		UntrackedAssets.AddString(PkgStr);
		UE_LOGFMT(LogAngelscript, Warning, "Untracked local asset not in source control: {}", PkgStr);
	}
	else if (State == "Conflicted")
	{
		ConflictedAssets.AddString(PkgStr);
		UE_LOGFMT(LogAngelscript, Warning, "Source control conflict detected on asset: {}", PkgStr);
	}
	else
	{
		TrackedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedArtAssets", ArtAssets.Num());
Report.SetNumberField("trackedCount", TrackedCount);
Report.SetNumberField("untrackedCount", UntrackedAssets.Num());
Report.SetNumberField("conflictedCount", ConflictedAssets.Num());
Report.SetArrayField("untrackedAssets", UntrackedAssets);
Report.SetArrayField("conflictedAssets", ConflictedAssets);

UE_LOGFMT(LogAngelscript, Log, "Source control hygiene check: {} tracked, {} untracked, {} conflicted.", TrackedCount, UntrackedAssets.Num(), ConflictedAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
