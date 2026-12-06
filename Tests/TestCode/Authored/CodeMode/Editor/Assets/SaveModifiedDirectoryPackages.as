/**
 * @version v1
 * @summary Saves modified packages in /Game/Data/Balance/ using UEditorAssetSubsystem with dirty-only filtering and reports per-asset save outcomes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AssetRegistry
 *
 * save-modified-directory-packages
 */
/**
 * @begin save-modified-directory-packages
 * @summary Iterates /Game/Data/Balance/ packages and invokes UEditorAssetSubsystem::SaveAsset with bOnlyIfIsDirty enabled, then validates directory save completion.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for directory package saving.");
}

const FString TargetDir = "/Game/Data/Balance";
TArray<FAssetData> BalanceAssets;
AssetRegistry::GetAssetsByPath(FName(TargetDir), BalanceAssets, true);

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

	FString PkgPath = f"{PkgName}";
	bool bSaved = AssetSubsys.SaveAsset(PkgPath, true);
	if (bSaved)
	{
		SavedPackages.AddString(PkgPath);
	}
	else
	{
		FailedPackages.AddString(PkgPath);
	}
}

bool bDirectorySaved = AssetSubsys.SaveDirectory(TargetDir, true, true);

FJsonObject Report;
Report.SetStringField("targetDirectory", TargetDir);
Report.SetNumberField("uniquePackagesProcessed", Processed.Num());
Report.SetNumberField("savedCount", SavedPackages.Num());
Report.SetNumberField("failedCount", FailedPackages.Num());
Report.SetBoolField("directorySaveSucceeded", bDirectorySaved);
Report.SetArrayField("failedPackages", FailedPackages);

if (FailedPackages.Num() > 0 || !bDirectorySaved)
{
	Warning(f"Save pass for {TargetDir} encountered {FailedPackages.Num()} package save failures.");
}
else
{
	Log(f"Saved dirty packages under {TargetDir} ({SavedPackages.Num()} packages processed cleanly).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
