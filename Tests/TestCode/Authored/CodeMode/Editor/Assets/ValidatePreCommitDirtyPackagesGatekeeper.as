/**
 * @version v1
 * @summary Enforces a pre-commit cleanliness gatekeeper by saving dirty packages and inspecting source control status across selected Content Browser assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * validate-pre-commit-dirty-packages-gatekeeper
 */
/**
 * @begin validate-pre-commit-dirty-packages-gatekeeper
 * @summary Saves pending dirty packages via EditorFileUtils::SaveDirtyPackages and verifies every selected Content Browser asset is cleanly checked out or added.
 * @topic CodeMode
 */
TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

bool bSavedDirty = EditorFileUtils::SaveDirtyPackages(true, true, true);

int32 ReadyForSubmit = 0;
FJsonArray BlockingAssets;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FString PkgPath = FString::Format("{}", SelectedAssets[Index].PackageName);
	FString FileState;
	bool bQueried = SourceControl::GetFileState(PkgPath, FileState);

	if (!bQueried || FileState == "NotControlled" || FileState == "CheckedOutByOther" || FileState == "OutOfDate")
	{
		FJsonObject Blocker;
		Blocker.SetStringField("packageName", PkgPath);
		Blocker.SetStringField("sourceControlState", bQueried ? FileState : "QueryFailed");
		BlockingAssets.AddObject(Blocker);
	}
	else
	{
		ReadyForSubmit += 1;
	}
}

bool bGatePassed = bSavedDirty && BlockingAssets.Num() == 0;
FJsonObject Report;
Report.SetNumberField("selectedAssetCount", SelectedAssets.Num());
Report.SetBoolField("dirtyPackagesSaved", bSavedDirty);
Report.SetNumberField("readyForSubmitCount", ReadyForSubmit);
Report.SetNumberField("blockerCount", BlockingAssets.Num());
Report.SetBoolField("preCommitGatePassed", bGatePassed);
Report.SetArrayField("blockingAssets", BlockingAssets);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Pre-commit gatekeeper failed: dirtySaved={}, blockers={}.", bSavedDirty, BlockingAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Pre-commit gatekeeper passed for all {} selected assets.", ReadyForSubmit);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
