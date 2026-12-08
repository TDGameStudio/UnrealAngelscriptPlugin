/**
 * @version v1
 * @summary Inspect checked-out packages under /Game/Design via SourceControl and save dirty packages cleanly through EditorFileUtils.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * batch-save-dirty-packages-under-folder
 */
/**
 * @begin batch-save-dirty-packages-under-folder
 * @summary Query /Game/Design packages, inspect SourceControl file state for checked-out assets, and invoke EditorFileUtils::SaveDirtyPackages.
 * @topic CodeMode
 */
TArray<FAssetData> DesignAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Design"), DesignAssets, true, false);

FJsonArray CheckedOutPackages;
FJsonArray ReadOnlySkipped;

for (int32 Index = 0; Index < DesignAssets.Num(); ++Index)
{
	FAssetData Asset = DesignAssets[Index];
	FString PkgStr = FString::Format("{}", Asset.PackageName);
	FString ScState = SourceControl::GetFileState(PkgStr);

	if (ScState == "CheckedOut" || ScState == "Added" || ScState == "Writable")
	{
		CheckedOutPackages.AddString(PkgStr);
	}
	else if (ScState == "ReadOnly")
	{
		ReadOnlySkipped.AddString(PkgStr);
	}
}

bool bSavedOk = false;
if (CheckedOutPackages.Num() > 0)
{
	bSavedOk = EditorFileUtils::SaveDirtyPackages(false, true, true);
	UE_LOGFMT(LogAngelscript, Log, "Triggered dirty package save across {} writable /Game/Design package(s).", CheckedOutPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No writable or checked-out packages found under /Game/Design.");
}

FJsonObject Report;
Report.SetNumberField("scannedDesignAssets", DesignAssets.Num());
Report.SetNumberField("writableOrCheckedOutCount", CheckedOutPackages.Num());
Report.SetNumberField("readOnlySkippedCount", ReadOnlySkipped.Num());
Report.SetBoolField("saveDirtySucceeded", bSavedOk);
Report.SetArrayField("checkedOutPackages", CheckedOutPackages);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
