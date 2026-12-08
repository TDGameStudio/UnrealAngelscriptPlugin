/**
 * @version v1
 * @summary Checks out dirty editor packages in source control while skipping files already locked by teammates or marked read-only out of sync.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * batch-checkout-dirty-packages-in-source-control
 */
/**
 * @begin batch-checkout-dirty-packages-in-source-control
 * @summary Collects dirty packages via FEditorFileUtils, verifies ISourceControlModule lock status, and executes batch checkout for eligible files.
 * @topic CodeMode
 */
if (!SourceControl::IsEnabled())
{
	UE_LOGFMT(LogAngelscript, Warning, "Source control provider is not enabled; skipping batch checkout.");
	FJsonObject DisabledReport;
	DisabledReport.SetBoolField("enabled", false);
	DisabledReport.SetNumberField("checkedOutCount", 0);
	CodeMode::SetResultJson(DisabledReport.SaveToString(false));
}
else
{
	TArray<FString> DirtyPackages;
	EditorFileUtils::GetDirtyContentPackages(DirtyPackages);

	TArray<FString> ToCheckOut;
	FJsonArray LockedByOthers;
	FJsonArray AlreadyCheckedOut;

	for (int32 Index = 0; Index < DirtyPackages.Num(); ++Index)
	{
		FString Pkg = DirtyPackages[Index];
		FSourceControlFileState State;
		if (!SourceControl::GetFileState(Pkg, State))
		{
			continue;
		}

		if (State.bIsCheckedOut || State.bIsAdded)
		{
			AlreadyCheckedOut.AddString(Pkg);
		}
		else if (State.bIsCheckedOutOther)
		{
			LockedByOthers.AddString(Pkg);
			UE_LOGFMT(LogAngelscript, Warning, "Cannot checkout {}: currently locked by {}.", Pkg, State.OtherUserBranchCheckedOut);
		}
		else if (State.bCanCheckout)
		{
			ToCheckOut.Add(Pkg);
		}
	}

	bool bCheckoutOk = true;
	if (ToCheckOut.Num() > 0)
	{
		bCheckoutOk = SourceControl::CheckOutFiles(ToCheckOut);
	}

	FJsonObject Report;
	Report.SetBoolField("enabled", true);
	Report.SetNumberField("dirtyCount", DirtyPackages.Num());
	Report.SetNumberField("newlyCheckedOutCount", ToCheckOut.Num());
	Report.SetNumberField("alreadyCheckedOutCount", AlreadyCheckedOut.Num());
	Report.SetNumberField("lockedByOthersCount", LockedByOthers.Num());
	Report.SetBoolField("checkoutSucceeded", bCheckoutOk);
	Report.SetArrayField("lockedByOthers", LockedByOthers);

	UE_LOGFMT(LogAngelscript, Log, "Source control batch checkout: {} checked out, {} locked by others.", ToCheckOut.Num(), LockedByOthers.Num());
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
