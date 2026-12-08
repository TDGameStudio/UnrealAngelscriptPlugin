/**
 * @version v1
 * @summary Audits source control states for /Game/Maps and /Game/Characters to flag remote locks, stale revisions, and unresolved merge conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-source-control-lock-and-conflict-states
 */
/**
 * @begin check-source-control-lock-and-conflict-states
 * @summary Queries ISourceControlModule states across high-contention map and character folders to surface teammate locks and out-of-date assets.
 * @topic CodeMode
 */
if (!SourceControl::IsEnabled())
{
	Throw("Source control must be enabled to run lock and conflict audit.");
}

TArray<FAssetData> MapAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Maps"), MapAssets, true);
TArray<FAssetData> CharacterAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), CharacterAssets, true);

TArray<FString> PackagePaths;
for (int32 Index = 0; Index < MapAssets.Num(); ++Index)
{
	PackagePaths.Add(MapAssets[Index].PackageName.ToString());
}
for (int32 Index = 0; Index < CharacterAssets.Num(); ++Index)
{
	PackagePaths.Add(CharacterAssets[Index].PackageName.ToString());
}

FJsonArray Conflicted;
FJsonArray OutOfDate;
FJsonArray LockedByOther;

for (int32 Index = 0; Index < PackagePaths.Num(); ++Index)
{
	FString Pkg = PackagePaths[Index];
	FSourceControlFileState State;
	if (!SourceControl::GetFileState(Pkg, State))
	{
		continue;
	}

	if (State.bIsConflicted)
	{
		Conflicted.AddString(Pkg);
		UE_LOGFMT(LogAngelscript, Warning, "Source control conflict detected on {}.", Pkg);
	}
	if (!State.bIsCurrent)
	{
		OutOfDate.AddString(Pkg);
	}
	if (State.bIsCheckedOutOther)
	{
		FJsonObject LockInfo;
		LockInfo.SetStringField("package", Pkg);
		LockInfo.SetStringField("lockedBy", State.OtherUserBranchCheckedOut);
		LockedByOther.AddObject(LockInfo);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedPackages", PackagePaths.Num());
Report.SetNumberField("conflictedCount", Conflicted.Num());
Report.SetNumberField("outOfDateCount", OutOfDate.Num());
Report.SetNumberField("lockedByOtherCount", LockedByOther.Num());
Report.SetArrayField("conflicted", Conflicted);
Report.SetArrayField("lockedByOther", LockedByOther);

UE_LOGFMT(LogAngelscript, Log, "Source control audit across {} assets: {} conflicted, {} stale, {} locked by others.", PackagePaths.Num(), Conflicted.Num(), OutOfDate.Num(), LockedByOther.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
