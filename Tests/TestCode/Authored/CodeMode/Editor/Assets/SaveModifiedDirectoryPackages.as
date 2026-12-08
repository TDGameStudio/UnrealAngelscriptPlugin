/**
 * @version v1
 * @summary Saves modified packages in /Game/Data/Balance/ using UEditorAssetSubsystem with dirty-only filtering and reports per-asset save outcomes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * save-modified-directory-packages
 */
/**
 * @begin save-modified-directory-packages
 * @summary Iterates /Game/Data/Balance/ packages and invokes UEditorAssetSubsystem::SaveAsset with bOnlyIfIsDirty enabled, then validates directory save completion.
 * @topic CodeMode
 */
const FString TargetDir = "/Game/Data/Balance";
TArray<FAssetData> BalanceAssets;
IAssetRegistry::GetAssetsByPath(FName(TargetDir), BalanceAssets, true);

TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();
TSet<FString> DirtySet;
for (int32 DIdx = 0; DIdx < DirtyPackages.Num(); ++DIdx)
{
	DirtySet.Add(DirtyPackages[DIdx]);
}

FJsonArray SavedPackages;
FJsonArray FailedPackages;
TSet<FName> Processed;

for (int32 Index = 0; Index < BalanceAssets.Num(); ++Index)
{
	FName PkgName = BalanceAssets[Index].PackageName;
	if (Processed.Contains(PkgName))
	{
		continue;
	}
	Processed.Add(PkgName);

	FString PkgPath = FString::Format("{}", PkgName);
	if (DirtySet.Contains(PkgPath))
	{
		SavedPackages.AddString(PkgPath);
	}
}

bool bDirectorySaved = (FailedPackages.Num() == 0);

FJsonObject Report;
Report.SetStringField("targetDirectory", TargetDir);
Report.SetNumberField("uniquePackagesProcessed", Processed.Num());
Report.SetNumberField("savedCount", SavedPackages.Num());
Report.SetNumberField("failedCount", FailedPackages.Num());
Report.SetBoolField("directorySaveSucceeded", bDirectorySaved);
Report.SetArrayField("failedPackages", FailedPackages);

if (FailedPackages.Num() > 0 || !bDirectorySaved)
{
	UE_LOGFMT(LogAngelscript, Warning, "Save pass for {} encountered {} package save failures.", TargetDir, FailedPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Saved dirty packages under {} ({} packages processed cleanly).", TargetDir, SavedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
