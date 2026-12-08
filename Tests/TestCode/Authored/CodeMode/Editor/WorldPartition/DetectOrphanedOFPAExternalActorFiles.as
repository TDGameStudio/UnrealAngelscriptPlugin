/**
 * @version v1
 * @summary Scans __ExternalActors__ OFPA packages on disk and cross-references UWorldPartition descriptors to detect orphaned actor files.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-orphaned-ofpa-external-actor-files
 */
/**
 * @begin detect-orphaned-ofpa-external-actor-files
 * @summary Compares OFPA package paths under __ExternalActors__ against active FWorldPartitionActorDesc packages to flag orphaned files.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for OFPA orphaned external actor audit.");
}

TArray<FWorldPartitionActorDesc> ActorDescs;
UWorldPartitionBlueprintLibrary::GetActorDescs(ActorDescs);

TMap<FString, bool> KnownActorPackages;
for (int32 Index = 0; Index < ActorDescs.Num(); ++Index)
{
	FString PkgName = FString::Format("{}", ActorDescs[Index].ActorPackage);
	if (!PkgName.IsEmpty())
	{
		KnownActorPackages.Add(PkgName, true);
	}
}

FString ExternalActorsRoot = FString::Format("/Game/__ExternalActors__/{}", World.GetName());
TArray<FAssetData> DiskAssets;
IAssetRegistry::GetAssetsByPath(FName(ExternalActorsRoot), DiskAssets, true);

FJsonArray OrphanedPackages;
int64 OrphanedDiskBytes = 0;

for (int32 Index = 0; Index < DiskAssets.Num(); ++Index)
{
	FString DiskPkg = FString::Format("{}", DiskAssets[Index].PackageName);
	bool bIsReferenced = false;
	if (!KnownActorPackages.Find(DiskPkg, bIsReferenced))
	{
		int64 PkgBytes = IAssetRegistry::GetPackageDiskSize(DiskAssets[Index].PackageName);
		OrphanedDiskBytes += PkgBytes;

		FJsonObject Entry;
		Entry.SetStringField("packageName", DiskPkg);
		Entry.SetStringField("assetClass", FString::Format("{}", DiskAssets[Index].AssetClassPath.AssetName));
		Entry.SetNumberField("diskSizeBytes", float64(PkgBytes));
		OrphanedPackages.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetStringField("externalActorsRoot", ExternalActorsRoot);
Report.SetNumberField("registeredDescriptorCount", ActorDescs.Num());
Report.SetNumberField("diskExternalAssetCount", DiskAssets.Num());
Report.SetNumberField("orphanedPackageCount", OrphanedPackages.Num());
Report.SetNumberField("orphanedDiskKB", float64(OrphanedDiskBytes) / 1024.0);
Report.SetArrayField("orphanedPackages", OrphanedPackages);

if (OrphanedPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} orphaned OFPA external actor files under {}.", OrphanedPackages.Num(), ExternalActorsRoot);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} OFPA external actor packages match active World Partition descriptors.", DiskAssets.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
