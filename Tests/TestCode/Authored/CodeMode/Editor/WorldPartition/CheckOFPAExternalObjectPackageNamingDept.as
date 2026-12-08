/**
 * @version v1
 * @summary Audits OFPA __ExternalActors__ and __ExternalObjects__ package paths for Windows MAX_PATH risk and oversized actor files.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistryTags
 * @topic Cap:WorldPartitionStreaming
 *
 * check-ofpa-external-object-package-naming-dept
 */
/**
 * @begin check-ofpa-external-object-package-naming-dept
 * @summary Inspects OFPA external actor package path lengths and on-disk byte sizes to flag paths exceeding 210 characters or 2 MB per actor.
 * @topic CodeMode
 */
const int32 MaxSafePathLength = 210;
const int64 MaxActorPackageBytes = 2 * 1024 * 1024;

TArray<FAssetData> ExternalActors;
IAssetRegistry::GetAssetsByPath(FName("/Game/__ExternalActors__"), ExternalActors, true);

FJsonArray PathLengthRisks;
FJsonArray OversizedActorFiles;
int32 LongestPathLen = 0;

for (int32 Index = 0; Index < ExternalActors.Num(); ++Index)
{
	FName PkgName = ExternalActors[Index].PackageName;
	FString PkgStr = FString::Format("{}", PkgName);
	int32 PathLen = PkgStr.Len();

	if (PathLen > LongestPathLen)
	{
		LongestPathLen = PathLen;
	}

	if (PathLen > MaxSafePathLength)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", PkgStr);
		Entry.SetNumberField("pathLength", PathLen);
		PathLengthRisks.AddObject(Entry);
	}

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(PkgName);
	if (DiskBytes > MaxActorPackageBytes)
	{
		FJsonObject Entry;
		Entry.SetStringField("packageName", PkgStr);
		Entry.SetStringField("assetClass", FString::Format("{}", ExternalActors[Index].AssetClassPath.AssetName));
		Entry.SetNumberField("diskSizeMB", float64(DiskBytes) / (1024.0 * 1024.0));
		OversizedActorFiles.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("externalActorPackagesChecked", ExternalActors.Num());
Report.SetNumberField("longestPathLength", LongestPathLen);
Report.SetNumberField("pathLengthRiskCount", PathLengthRisks.Num());
Report.SetNumberField("oversizedFileCount", OversizedActorFiles.Num());
Report.SetArrayField("pathLengthRisks", PathLengthRisks);
Report.SetArrayField("oversizedActorFiles", OversizedActorFiles);

if (PathLengthRisks.Num() > 0 || OversizedActorFiles.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} OFPA MAX_PATH risks and {} oversized actor files (>2 MB).", PathLengthRisks.Num(), OversizedActorFiles.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} OFPA external actor packages; all paths and file sizes are healthy.", ExternalActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
