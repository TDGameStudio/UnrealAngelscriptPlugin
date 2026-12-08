/**
 * @version v1
 * @summary Aggregates on-disk package sizes across major content domain folders and flags any folder exceeding its megabyte budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-directory-disk-size-budgets
 */
/**
 * @begin profile-directory-disk-size-budgets
 * @summary Sums IAssetRegistry::GetPackageDiskSize for Characters, Environments, Cinematics, and Audio folders and compares each against its MB budget.
 * @topic CodeMode
 */
TArray<FName> FolderPaths;
TArray<float64> BudgetMegabytes;

FolderPaths.Add(FName("/Game/Characters"));
BudgetMegabytes.Add(1500.0);

FolderPaths.Add(FName("/Game/Environments"));
BudgetMegabytes.Add(4000.0);

FolderPaths.Add(FName("/Game/Cinematics"));
BudgetMegabytes.Add(1000.0);

FolderPaths.Add(FName("/Game/Audio"));
BudgetMegabytes.Add(800.0);

FJsonArray FolderSummaries;
int32 OverBudgetFolders = 0;

for (int32 FolderIdx = 0; FolderIdx < FolderPaths.Num(); ++FolderIdx)
{
	FName FolderPath = FolderPaths[FolderIdx];
	float64 BudgetMB = BudgetMegabytes[FolderIdx];

	TArray<FAssetData> AssetsInFolder;
	IAssetRegistry::GetAssetsByPath(FolderPath, AssetsInFolder, true);

	TSet<FName> UniquePkgs;
	int64 FolderBytes = 0;
	for (int32 AssetIdx = 0; AssetIdx < AssetsInFolder.Num(); ++AssetIdx)
	{
		FName PkgName = AssetsInFolder[AssetIdx].PackageName;
		if (UniquePkgs.Contains(PkgName))
		{
			continue;
		}
		UniquePkgs.Add(PkgName);

		int64 PkgBytes = IAssetRegistry::GetPackageDiskSize(PkgName);
		if (PkgBytes > 0)
		{
			FolderBytes += PkgBytes;
		}
	}

	float64 ActualMB = float64(FolderBytes) / (1024.0 * 1024.0);
	bool bOverBudget = ActualMB > BudgetMB;
	if (bOverBudget)
	{
		OverBudgetFolders += 1;
	}

	FJsonObject Summary;
	Summary.SetStringField("folder", FString::Format("{}", FolderPath));
	Summary.SetNumberField("packageCount", UniquePkgs.Num());
	Summary.SetNumberField("actualMegabytes", ActualMB);
	Summary.SetNumberField("budgetMegabytes", BudgetMB);
	Summary.SetBoolField("overBudget", bOverBudget);
	Summary.SetNumberField("utilizationPercent", BudgetMB > 0.0 ? (100.0 * ActualMB / BudgetMB) : 0.0);
	FolderSummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetNumberField("foldersAudited", FolderPaths.Num());
Report.SetNumberField("overBudgetFolderCount", OverBudgetFolders);
Report.SetArrayField("folders", FolderSummaries);

if (OverBudgetFolders > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Directory disk budget audit found {} content domains exceeding their MB limits.", OverBudgetFolders);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} audited content domains are within disk size budgets.", FolderPaths.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
