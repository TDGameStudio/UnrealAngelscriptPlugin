/**
 * @version v1
 * @summary Inspects source control lock and revision status on selected Content Browser assets before running automated batch asset mutations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * verify-selected-assets-sc-lock-status
 */
/**
 * @begin verify-selected-assets-sc-lock-status
 * @summary Queries SourceControl::GetFileState on all selected Content Browser assets to separate editable packages from locked or stale files.
 * @topic CodeMode
 */
TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

FJsonArray EditableAssets;
FJsonArray LockedByOthers;
FJsonArray StaleRevisionAssets;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FString PkgPath = FString::Format("{}", SelectedAssets[Index].PackageName);
	FString State;
	if (!SourceControl::GetFileState(PkgPath, State))
	{
		FJsonObject UnknownObj;
		UnknownObj.SetStringField("packageName", PkgPath);
		UnknownObj.SetStringField("state", "Unavailable");
		StaleRevisionAssets.AddObject(UnknownObj);
		continue;
	}

	if (State == "CheckedOutByOther" || State == "Locked")
	{
		FJsonObject LockedObj;
		LockedObj.SetStringField("packageName", PkgPath);
		LockedObj.SetStringField("state", State);
		LockedByOthers.AddObject(LockedObj);
	}
	else if (State == "OutOfDate" || State == "Conflicted")
	{
		FJsonObject StaleObj;
		StaleObj.SetStringField("packageName", PkgPath);
		StaleObj.SetStringField("state", State);
		StaleRevisionAssets.AddObject(StaleObj);
	}
	else
	{
		EditableAssets.AddString(PkgPath);
	}
}

FJsonObject Report;
Report.SetNumberField("selectedCount", SelectedAssets.Num());
Report.SetNumberField("editableCount", EditableAssets.Num());
Report.SetNumberField("lockedByOthersCount", LockedByOthers.Num());
Report.SetNumberField("staleOrConflictedCount", StaleRevisionAssets.Num());
Report.SetArrayField("lockedByOthers", LockedByOthers);
Report.SetArrayField("staleOrConflicted", StaleRevisionAssets);

if (LockedByOthers.Num() > 0 || StaleRevisionAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Batch edit preflight blocked: {} locked by others, {} stale/conflicted.", LockedByOthers.Num(), StaleRevisionAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} selected assets are unlocked and current for batch editing.", EditableAssets.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
