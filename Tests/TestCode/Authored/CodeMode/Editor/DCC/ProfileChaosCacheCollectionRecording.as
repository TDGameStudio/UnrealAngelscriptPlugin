/**
 * @version v1
 * @summary Audits ChaosCacheCollection destruction recordings for excessive rigid-body particle counts, high sample tick rates, and oversized package footprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AssetRegistryTags
 *
 * profile-chaos-cache-collection-recording
 */
/**
 * @begin profile-chaos-cache-collection-recording
 * @summary Evaluates UChaosCacheCollection assets under /Game/Destruction against max recorded body count, duration, and 32 MB package size budgets.
 * @topic CodeMode
 */
TArray<FAssetData> DestructionAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Destruction"), DestructionAssets, true);

const int32 MaxRecordedBodies = 1000;
const float32 MaxCacheDurationSec = 12.0f;
const int64 MaxCollectionDiskBytes = 32 * 1024 * 1024;

int32 CollectionsChecked = 0;
int32 TotalSubCaches = 0;
int32 OverBodyCount = 0;
int32 OverDiskCount = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < DestructionAssets.Num(); ++Index)
{
	FAssetData Asset = DestructionAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("ChaosCacheCollection"))
	{
		continue;
	}

	UObject CollectionObj = Asset.GetAsset();
	if (CollectionObj == nullptr)
	{
		continue;
	}

	CollectionsChecked += 1;
	int32 SubCacheCount = 0;
	int32 PeakBodies = 0;
	float32 MaxDuration = 0.0f;
	float32 SampleRateHz = 0.0f;
	ChaosCacheAudit::GetCollectionMetrics(CollectionObj, SubCacheCount, PeakBodies, MaxDuration, SampleRateHz);

	TotalSubCaches += SubCacheCount;
	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);

	bool bTooManyBodies = PeakBodies > MaxRecordedBodies;
	bool bTooLong = MaxDuration > MaxCacheDurationSec;
	bool bTooLarge = DiskBytes > MaxCollectionDiskBytes;

	if (bTooManyBodies)
	{
		OverBodyCount += 1;
	}
	if (bTooLarge)
	{
		OverDiskCount += 1;
	}

	if (bTooManyBodies || bTooLong || bTooLarge || SampleRateHz > 60.5f)
	{
		FJsonObject Hit;
		Hit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Hit.SetNumberField("subCacheCount", SubCacheCount);
		Hit.SetNumberField("peakRecordedBodies", PeakBodies);
		Hit.SetNumberField("maxDurationSeconds", MaxDuration);
		Hit.SetNumberField("sampleRateHz", SampleRateHz);
		Hit.SetNumberField("diskMB", float64(DiskBytes) / (1024.0 * 1024.0));
		Violations.AddObject(Hit);
	}
}

FJsonObject Report;
Report.SetNumberField("collectionsChecked", CollectionsChecked);
Report.SetNumberField("totalSubCaches", TotalSubCaches);
Report.SetNumberField("overBodyBudgetCount", OverBodyCount);
Report.SetNumberField("overDiskBudgetCount", OverDiskCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "ChaosCache audit flagged {} collections exceeding destruction recording budgets.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "ChaosCache audit passed across {} collections ({} sub-caches).", CollectionsChecked, TotalSubCaches);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
