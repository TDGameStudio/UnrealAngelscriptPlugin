/**
 * @version v1
 * @summary Identifies checked-out /Game/ packages with zero local modifications and invokes Source Control revert-unchanged to keep changelists clean.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * revert-unchanged-checked-out-packages
 */
/**
 * @begin revert-unchanged-checked-out-packages
 * @summary Scans /Game/ packages via SourceControl::GetFileState to gather checked-out files and executes SourceControl::RevertUnchangedFiles to drop no-op edits.
 * @topic CodeMode
 */
TArray<FAssetData> GameAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), GameAssets, true);

TSet<FName> SeenPackages;
TArray<FString> CheckedOutPackages;

for (int32 Index = 0; Index < GameAssets.Num(); ++Index)
{
	FName PkgName = GameAssets[Index].PackageName;
	if (SeenPackages.Contains(PkgName))
	{
		continue;
	}
	SeenPackages.Add(PkgName);

	FString PkgPath = FString::Format("{}", PkgName);
	FSourceControlFileState State;
	if (SourceControl::GetFileState(PkgPath, State) && State.bIsCheckedOut)
	{
		CheckedOutPackages.Add(PkgPath);
	}
}

TArray<FString> RevertedFiles;
bool bRevertSucceeded = false;
if (CheckedOutPackages.Num() > 0)
{
	bRevertSucceeded = SourceControl::RevertUnchangedFiles(CheckedOutPackages, RevertedFiles);
}

FJsonArray RevertedJson;
for (int32 Idx = 0; Idx < RevertedFiles.Num(); ++Idx)
{
	RevertedJson.AddString(RevertedFiles[Idx]);
}

FJsonObject Report;
Report.SetNumberField("packagesScanned", SeenPackages.Num());
Report.SetNumberField("checkedOutPackagesFound", CheckedOutPackages.Num());
Report.SetNumberField("revertedUnchangedCount", RevertedFiles.Num());
Report.SetNumberField("remainingModifiedCount", CheckedOutPackages.Num() - RevertedFiles.Num());
Report.SetBoolField("revertSucceeded", bRevertSucceeded);
Report.SetArrayField("revertedPackages", RevertedJson);

UE_LOGFMT(LogAngelscript, Log, "Revert-unchanged checked {} checked-out packages and reverted {} unchanged files.", CheckedOutPackages.Num(), RevertedFiles.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
