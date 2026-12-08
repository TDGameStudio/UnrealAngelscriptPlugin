/**
 * @version v1
 * @summary Audits iOS shipping asset bundle sizes against the 200 MB cellular download advisory threshold and the 4 GB App Store IPA ceiling.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * check-ios-app-store-binary-on-demand-resource-bd
 */
/**
 * @begin check-ios-app-store-binary-on-demand-resource-bd
 * @summary Evaluates /Game/IOS and /Game/Startup package sizes and On-Demand Resource chunk tags against Apple App Store distribution limits.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

const int64 IosCellularThresholdBytes = 200 * 1024 * 1024;
const int64 IosIpaHardLimitBytes = 4096 * 1024 * 1024;
const int64 IosOdrSingleTagLimitBytes = 512 * 1024 * 1024;

TSet<FName> SeenPackages;
TMap<FString, int64> BytesByOdrTag;
int64 InitialInstallBytes = 0;
int64 TotalIpaBytes = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (SeenPackages.Contains(Asset.PackageName))
	{
		continue;
	}
	SeenPackages.Add(Asset.PackageName);

	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes <= 0)
	{
		continue;
	}

	FString OdrTag;
	bool bHasOdrTag = IAssetRegistry::GetAssetTagValue(Asset, FName("IOS_ODRTag"), OdrTag) && !OdrTag.IsEmpty();
	if (bHasOdrTag)
	{
		int64 PrevTagBytes = 0;
		if (BytesByOdrTag.Find(OdrTag, PrevTagBytes))
		{
			BytesByOdrTag[OdrTag] = PrevTagBytes + DiskBytes;
		}
		else
		{
			BytesByOdrTag.Add(OdrTag, DiskBytes);
		}
	}
	else
	{
		InitialInstallBytes += DiskBytes;
	}

	TotalIpaBytes += DiskBytes;
}

FJsonArray OversizedOdrTags;
for (auto& __Pair : BytesByOdrTag)
{
	auto TagKey = __Pair.Key;
	auto TagBytes = __Pair.Value;
	if (TagBytes > IosOdrSingleTagLimitBytes)
	{
		FJsonObject Hit;
		Hit.SetStringField("odrTag", TagKey);
		Hit.SetNumberField("sizeMB", float64(TagBytes) / (1024.0 * 1024.0));
		Hit.SetNumberField("limitMB", 512.0);
		OversizedOdrTags.AddObject(Hit);
	}
}

bool bExceedsCellular = InitialInstallBytes > IosCellularThresholdBytes;
bool bExceedsIpaCap = TotalIpaBytes > IosIpaHardLimitBytes;

FJsonObject Report;
Report.SetNumberField("packagesEvaluated", SeenPackages.Num());
Report.SetNumberField("initialInstallMB", float64(InitialInstallBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalIpaMB", float64(TotalIpaBytes) / (1024.0 * 1024.0));
Report.SetBoolField("exceedsCellularAdvisory", bExceedsCellular);
Report.SetBoolField("exceedsIpaHardCap", bExceedsIpaCap);
Report.SetNumberField("odrTagCount", BytesByOdrTag.Num());
Report.SetArrayField("oversizedOdrTags", OversizedOdrTags);

if (bExceedsIpaCap || OversizedOdrTags.Num() > 0 || bExceedsCellular)
{
	UE_LOGFMT(LogAngelscript, Warning, "iOS App Store budget audit flagged initial install {} MB, total IPA {} MB, {} oversized ODR tags.", InitialInstallBytes / (1024 * 1024), TotalIpaBytes / (1024 * 1024), OversizedOdrTags.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "iOS App Store budgets passed: initial install {} MB across {} packages.", InitialInstallBytes / (1024 * 1024), SeenPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
