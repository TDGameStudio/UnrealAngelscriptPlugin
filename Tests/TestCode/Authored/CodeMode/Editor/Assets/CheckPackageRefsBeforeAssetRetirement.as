/**
 * @version v1
 * @summary Evaluates every asset queued in /Game/RetirementQueue/ using UEditorAssetSubsystem::FindPackageReferencersForAsset to separate safe deletions from blocked assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-package-refs-before-asset-retirement
 */
/**
 * @begin check-package-refs-before-asset-retirement
 * @summary Queries disk and memory package referencers for each asset under /Game/RetirementQueue/ and categorizes packages as safeToRetire or blockedByReferencers.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions RefOpts;
RefOpts.bIncludeHardPackageReferences = true;
RefOpts.bIncludeSoftPackageReferences = true;

TArray<FAssetData> QueuedAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/RetirementQueue"), QueuedAssets, true);

FJsonArray SafeToDelete;
FJsonArray BlockedAssets;
TSet<FName> ProcessedPkgs;

for (int32 Index = 0; Index < QueuedAssets.Num(); ++Index)
{
	FName PkgName = QueuedAssets[Index].PackageName;
	if (ProcessedPkgs.Contains(PkgName))
	{
		continue;
	}
	ProcessedPkgs.Add(PkgName);

	FString PkgPath = FString::Format("{}", PkgName);
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(PkgName, RefOpts, Referencers);

	FJsonArray ExternalRefs;
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		if (Referencers[RefIdx] != PkgName)
		{
			ExternalRefs.AddString(FString::Format("{}", Referencers[RefIdx]));
		}
	}

	if (ExternalRefs.Num() == 0)
	{
		SafeToDelete.AddString(PkgPath);
	}
	else
	{
		FJsonObject Blocker;
		Blocker.SetStringField("retirementPackage", PkgPath);
		Blocker.SetNumberField("referencerCount", ExternalRefs.Num());
		Blocker.SetArrayField("referencers", ExternalRefs);
		BlockedAssets.AddObject(Blocker);
	}
}

FJsonObject Report;
Report.SetNumberField("queuedPackagesAudited", ProcessedPkgs.Num());
Report.SetNumberField("safeToRetireCount", SafeToDelete.Num());
Report.SetNumberField("blockedByReferencersCount", BlockedAssets.Num());
Report.SetArrayField("safeToRetire", SafeToDelete);
Report.SetArrayField("blockedAssets", BlockedAssets);

if (BlockedAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Retirement queue audit found {} packages still referenced by live content ({} safe to delete).", BlockedAssets.Num(), SafeToDelete.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} packages in /Game/RetirementQueue/ have zero external referencers and are safe to delete.", SafeToDelete.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
