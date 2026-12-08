/**
 * @version v1
 * @summary Evaluates Alembic UGeometryCache peak per-frame vertex counts, varying-topology track flags, and disk footprint against streaming budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistryTags
 *
 * profile-alembic-geometry-cache-vertex-disk
 */
/**
 * @begin profile-alembic-geometry-cache-vertex-disk
 * @summary Audits all UGeometryCache packages in /Game for peak vertex count over 150k and disk size over 64 MB, highlighting expensive varying-topology caches.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

const int32 MaxPeakVertices = 150000;
const int64 MaxCacheDiskBytes = 64 * 1024 * 1024;
int32 CachesAudited = 0;
int32 VaryingTopologyCount = 0;
int64 TotalCacheDiskBytes = 0;
FJsonArray OverBudgetCaches;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("GeometryCache"))
	{
		continue;
	}

	UObject CacheObj = Asset.GetAsset();
	if (CacheObj == nullptr)
	{
		continue;
	}

	CachesAudited += 1;
	int32 PeakVerts = 0;
	int32 TrackCount = 0;
	bool bHasVaryingTopology = false;
	GeometryCacheAudit::GetGeometryBudgetStats(CacheObj, PeakVerts, TrackCount, bHasVaryingTopology);

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes > 0)
	{
		TotalCacheDiskBytes += DiskBytes;
	}
	if (bHasVaryingTopology)
	{
		VaryingTopologyCount += 1;
	}

	bool bOverVerts = PeakVerts > MaxPeakVertices;
	bool bOverDisk = DiskBytes > MaxCacheDiskBytes;
	if (bOverVerts || bOverDisk)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("peakVertices", PeakVerts);
		Hit.SetNumberField("trackCount", TrackCount);
		Hit.SetBoolField("varyingTopology", bHasVaryingTopology);
		Hit.SetNumberField("diskMB", float64(DiskBytes) / (1024.0 * 1024.0));
		OverBudgetCaches.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("cachesAudited", CachesAudited);
Report.SetNumberField("varyingTopologyCount", VaryingTopologyCount);
Report.SetNumberField("totalAlembicDiskMB", float64(TotalCacheDiskBytes) / (1024.0 * 1024.0));
Report.SetNumberField("overBudgetCount", OverBudgetCaches.Num());
Report.SetArrayField("overBudgetCaches", OverBudgetCaches);

if (OverBudgetCaches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Alembic budget audit flagged {} caches exceeding {} vertices or 64 MB disk footprint.", OverBudgetCaches.Num(), MaxPeakVertices);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Alembic budget audit passed across {} caches totaling {} MB.", CachesAudited, TotalCacheDiskBytes / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
