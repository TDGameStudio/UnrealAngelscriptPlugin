/**
 * @version v1
 * @summary Computes downstream AssetRegistry referencer blast radius for MD5-stale art assets before executing a batch reimport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * check-reimport-dependencies-before-batch-sync
 */
/**
 * @begin check-reimport-dependencies-before-batch-sync
 * @summary Queries hard and soft package referencers for stale art assets so technical artists can assess level and Blueprint impact prior to reimporting.
 * @topic CodeMode
 */
TArray<FAssetData> ArtAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/Environment"), ArtAssets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;

FJsonArray ImpactReports;
int32 StaleAssetCount = 0;
int32 HighImpactCount = 0;

for (int32 Index = 0; Index < ArtAssets.Num(); ++Index)
{
	UObject Asset = ArtAssets[Index].GetAsset();
	if (Asset == nullptr)
	{
		continue;
	}

	FSourceFileSyncDiff Diff = ReimportAudit::DiffSourceFileMd5AndTimestamp(Asset);
	if (!Diff.bHasImportData || !Diff.bSourceFileExists || !Diff.bMd5Differs)
	{
		continue;
	}

	StaleAssetCount += 1;
	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(ArtAssets[Index].PackageName, RefOptions, Referencers);

	if (Referencers.Num() >= 10)
	{
		HighImpactCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("assetPath", Asset.GetPathName());
	Entry.SetStringField("sourceFile", Diff.ResolvedSourcePath);
	Entry.SetNumberField("referencerCount", Referencers.Num());
	Entry.SetBoolField("highBlastRadius", Referencers.Num() >= 10);
	ImpactReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("staleAssetCount", StaleAssetCount);
Report.SetNumberField("highImpactCount", HighImpactCount);
Report.SetArrayField("impactReports", ImpactReports);

UE_LOGFMT(LogAngelscript, Log, "Found {} stale environment assets prior to batch reimport; {} have 10 or more referencers.", StaleAssetCount, HighImpactCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
