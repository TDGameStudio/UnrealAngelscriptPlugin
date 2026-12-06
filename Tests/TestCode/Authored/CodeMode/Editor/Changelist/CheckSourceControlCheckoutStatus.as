/**
 * @version v1
 * @summary Audits Source Control file states for all currently selected Content Browser assets, classifying checked-out, locked, out-of-date, and untracked files.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-source-control-checkout-status
 */
/**
 * @begin check-source-control-checkout-status
 * @summary Queries ContentBrowser::GetSelectedAssets and SourceControl::GetFileState to produce a structured revision-control readiness report.
 * @topic CodeMode
 */
TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

int32 CheckedOutBySelf = 0;
int32 LockedByOther = 0;
int32 OutOfDateCount = 0;
int32 NotInDepotCount = 0;
FJsonArray AssetStates;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FString PkgPath = f"{SelectedAssets[Index].PackageName}";
	FSourceControlFileState State;
	bool bQueried = SourceControl::GetFileState(PkgPath, State);

	FJsonObject Entry;
	Entry.SetStringField("packageName", PkgPath);
	Entry.SetBoolField("stateQueried", bQueried);

	if (bQueried)
	{
		Entry.SetBoolField("isSourceControlled", State.bIsSourceControlled);
		Entry.SetBoolField("isCheckedOut", State.bIsCheckedOut);
		Entry.SetBoolField("isCheckedOutOther", State.bIsCheckedOutOther);
		Entry.SetBoolField("isCurrent", State.bIsCurrent);
		Entry.SetStringField("checkedOutBy", State.CheckedOutOtherUser);

		if (!State.bIsSourceControlled)
		{
			NotInDepotCount += 1;
		}
		if (State.bIsCheckedOut)
		{
			CheckedOutBySelf += 1;
		}
		if (State.bIsCheckedOutOther)
		{
			LockedByOther += 1;
		}
		if (State.bIsSourceControlled && !State.bIsCurrent)
		{
			OutOfDateCount += 1;
		}
	}

	AssetStates.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("selectedAssetCount", SelectedAssets.Num());
Report.SetNumberField("checkedOutBySelf", CheckedOutBySelf);
Report.SetNumberField("lockedByOther", LockedByOther);
Report.SetNumberField("outOfDateCount", OutOfDateCount);
Report.SetNumberField("notInDepotCount", NotInDepotCount);
Report.SetArrayField("assetStates", AssetStates);

if (LockedByOther > 0 || OutOfDateCount > 0)
{
	Warning(f"Source Control audit found {LockedByOther} locked-by-other and {OutOfDateCount} out-of-date selected assets.");
}
else
{
	Log(f"Source Control audit inspected {SelectedAssets.Num()} selected assets ({CheckedOutBySelf} checked out, {NotInDepotCount} untracked).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
