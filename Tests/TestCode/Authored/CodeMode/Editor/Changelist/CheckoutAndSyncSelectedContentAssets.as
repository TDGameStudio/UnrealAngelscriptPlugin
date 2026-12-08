/**
 * @version v1
 * @summary Checks out eligible selected Content Browser assets in Source Control while skipping files already checked out, locked by another user, or out of date.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * checkout-and-sync-selected-content-assets
 */
/**
 * @begin checkout-and-sync-selected-content-assets
 * @summary Filters ContentBrowser::GetSelectedAssets using SourceControl::GetFileState and calls SourceControl::CheckOutFiles only on safe, up-to-date packages.
 * @topic CodeMode
 */
TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

TArray<FString> EligiblePackages;
FJsonArray SkippedBlocked;
FJsonArray AlreadyCheckedOut;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FString PkgPath = FString::Format("{}", SelectedAssets[Index].PackageName);
	FSourceControlFileState State;
	if (!SourceControl::GetFileState(PkgPath, State))
	{
		FJsonObject SkipObj;
		SkipObj.SetStringField("packageName", PkgPath);
		SkipObj.SetStringField("reason", "SourceControlUnavailable");
		SkippedBlocked.AddObject(SkipObj);
		continue;
	}

	if (State.bIsCheckedOut)
	{
		AlreadyCheckedOut.AddString(PkgPath);
		continue;
	}

	if (State.bIsCheckedOutOther)
	{
		FJsonObject LockedObj;
		LockedObj.SetStringField("packageName", PkgPath);
		LockedObj.SetStringField("reason", "LockedByOtherUser");
		LockedObj.SetStringField("lockedBy", State.CheckedOutOtherUser);
		SkippedBlocked.AddObject(LockedObj);
		continue;
	}

	if (State.bIsSourceControlled && !State.bIsCurrent)
	{
		FJsonObject StaleObj;
		StaleObj.SetStringField("packageName", PkgPath);
		StaleObj.SetStringField("reason", "OutOfDateSyncRequired");
		SkippedBlocked.AddObject(StaleObj);
		continue;
	}

	if (State.bIsSourceControlled && State.bCanCheckOut)
	{
		EligiblePackages.Add(PkgPath);
	}
}

bool bCheckoutSucceeded = false;
if (EligiblePackages.Num() > 0)
{
	bCheckoutSucceeded = SourceControl::CheckOutFiles(EligiblePackages);
}

FJsonArray CheckedOutList;
for (int32 Idx = 0; Idx < EligiblePackages.Num(); ++Idx)
{
	CheckedOutList.AddString(EligiblePackages[Idx]);
}

FJsonObject Report;
Report.SetNumberField("selectedAssetCount", SelectedAssets.Num());
Report.SetNumberField("alreadyCheckedOutCount", AlreadyCheckedOut.Num());
Report.SetNumberField("eligibleForCheckoutCount", EligiblePackages.Num());
Report.SetNumberField("skippedBlockedCount", SkippedBlocked.Num());
Report.SetBoolField("checkoutSucceeded", bCheckoutSucceeded);
Report.SetArrayField("checkedOutPackages", CheckedOutList);
Report.SetArrayField("skippedBlocked", SkippedBlocked);

UE_LOGFMT(LogAngelscript, Log, "Source Control checkout processed {} selected assets: {} requested, {} blocked.", SelectedAssets.Num(), EligiblePackages.Num(), SkippedBlocked.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
