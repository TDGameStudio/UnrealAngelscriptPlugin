/**
 * @version v1
 * @summary Reads FPackageFileSummary UE5 package versions via FPackageReader to build a prioritized resave queue for outdated assets below the project baseline.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * queue-outdated-file-version-ue-pkgs-for-resave
 */
/**
 * @begin queue-outdated-file-version-ue-pkgs-for-resave
 * @summary Compares each package's FileVersionUE5 and Licensee version against current engine version constants and groups legacy packages by version bucket.
 * @topic CodeMode
 */
const int32 TargetFileVersionUE5 = EUnrealEngineObjectUE5Version::AUTOMATIC_VERSION;
const int32 MinAllowedUE5Version = TargetFileVersionUE5 - 4;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

TSet<FName> SeenPackages;
TMap<int32, int32> VersionHistogram;
FJsonArray ResaveQueue;
int32 LegacyUE4Packages = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FName PackageName = AllAssets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	FPackageFileSummary Summary = Reader.GetPackageFileSummary();
	int32 UE5Ver = Summary.GetFileVersionUE().FileVersionUE5;
	int32 UE4Ver = Summary.GetFileVersionUE().FileVersionUE4;

	int32 BucketCount = 0;
	if (VersionHistogram.Find(UE5Ver, BucketCount))
	{
		VersionHistogram[UE5Ver] = BucketCount + 1;
	}
	else
	{
		VersionHistogram.Add(UE5Ver, 1);
	}

	if (UE5Ver == 0)
	{
		LegacyUE4Packages += 1;
	}

	if (UE5Ver < MinAllowedUE5Version)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", PackageName));
		Item.SetNumberField("fileVersionUE4", UE4Ver);
		Item.SetNumberField("fileVersionUE5", UE5Ver);
		Item.SetNumberField("versionDelta", TargetFileVersionUE5 - UE5Ver);
		Item.SetStringField("savedByEngine", Summary.SavedByEngineVersion.ToString());
		ResaveQueue.AddObject(Item);
	}
}

FJsonObject HistogramJson;
for (auto& __Pair : VersionHistogram)
{
	auto VersionKey = __Pair.Key;
	auto CountValue = __Pair.Value;
	HistogramJson.SetNumberField(FString::Format("UE5_{}", VersionKey), CountValue);
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("targetFileVersionUE5", TargetFileVersionUE5);
Report.SetNumberField("minAllowedUE5Version", MinAllowedUE5Version);
Report.SetNumberField("legacyUE4PackageCount", LegacyUE4Packages);
Report.SetNumberField("outdatedResaveQueueCount", ResaveQueue.Num());
Report.SetObjectField("versionHistogram", HistogramJson);
Report.SetArrayField("resaveQueue", ResaveQueue);

if (ResaveQueue.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Queued {} outdated packages (including {} UE4-era files) for batch resave.", ResaveQueue.Num(), LegacyUE4Packages);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} packages meet the minimum UE5 serialization version ({}).", SeenPackages.Num(), MinAllowedUE5Version);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
