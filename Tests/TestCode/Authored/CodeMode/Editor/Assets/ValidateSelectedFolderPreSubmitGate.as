/**
 * @version v1
 * @summary Runs a single-click artist pre-submit gatekeeper across selected Content Browser assets combining source control status and illegal dependency checks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * validate-selected-folder-pre-submit-gate
 */
/**
 * @begin validate-selected-folder-pre-submit-gate
 * @summary Checks selected Content Browser assets for untracked source control state and dependencies into /Game/Developers/ or /Game/Temp/ before changelist submission.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> SelectedAssets;
ContentBrowser::GetSelectedAssets(SelectedAssets);

FJsonArray UntrackedAssets;
FJsonArray IllegalDependencies;
int32 CleanAssets = 0;

for (int32 Index = 0; Index < SelectedAssets.Num(); ++Index)
{
	FAssetData Asset = SelectedAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackageName);
	bool bHasIssue = false;

	FString ScState;
	if (!SourceControl::GetFileState(PkgPath, ScState) || ScState == "NotControlled")
	{
		UntrackedAssets.AddString(PkgPath);
		bHasIssue = true;
	}

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", DirectDeps[DepIdx]);
		if (DepStr.StartsWith("/Game/Developers/") || DepStr.StartsWith("/Game/Temp/"))
		{
			FJsonObject DepIssue;
			DepIssue.SetStringField("selectedPackage", PkgPath);
			DepIssue.SetStringField("illegalDependency", DepStr);
			IllegalDependencies.AddObject(DepIssue);
			bHasIssue = true;
		}
	}

	if (!bHasIssue)
	{
		CleanAssets += 1;
	}
}

bool bSubmitApproved = UntrackedAssets.Num() == 0 && IllegalDependencies.Num() == 0;
FJsonObject Report;
Report.SetNumberField("selectedCount", SelectedAssets.Num());
Report.SetNumberField("cleanAssetCount", CleanAssets);
Report.SetNumberField("untrackedCount", UntrackedAssets.Num());
Report.SetNumberField("illegalDependencyCount", IllegalDependencies.Num());
Report.SetBoolField("submitApproved", bSubmitApproved);
Report.SetArrayField("untrackedAssets", UntrackedAssets);
Report.SetArrayField("illegalDependencies", IllegalDependencies);

if (!bSubmitApproved)
{
	UE_LOGFMT(LogAngelscript, Warning, "Artist pre-submit gate rejected changelist: {} untracked, {} illegal dependencies.", UntrackedAssets.Num(), IllegalDependencies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Artist pre-submit gate approved all {} selected assets.", CleanAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
