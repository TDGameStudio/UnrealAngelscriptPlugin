/**
 * @version v1
 * @summary Profiles serialized memory footprint and container slack per UClass using FArchiveCountMem across loaded /Game/ assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SerializationMemory
 *
 * profile-archive-count-mem-overhead-asset-class
 */
/**
 * @begin profile-archive-count-mem-overhead-asset-class
 * @summary Runs FArchiveCountMem on loaded /Game/ assets to aggregate GetNum and GetMax bytes per asset class and flag classes with excessive container slack.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

TMap<FString, int64> UsedBytesByClass;
TMap<FString, int64> MaxBytesByClass;
TMap<FString, int32> CountByClass;
int32 ProfiledCount = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	if (!AllAssets[Index].IsAssetLoaded())
	{
		continue;
	}

	UObject AssetObj = AllAssets[Index].GetAsset();
	if (AssetObj == nullptr)
	{
		continue;
	}

	FArchiveCountMem CountAr(AssetObj, true);
	int64 UsedBytes = CountAr.GetNum();
	int64 MaxBytes = CountAr.GetMax();
	ProfiledCount += 1;

	FString ClassName = AssetObj.GetClass().GetName();
	int64 PrevUsed = 0;
	if (UsedBytesByClass.Find(ClassName, PrevUsed))
	{
		UsedBytesByClass[ClassName] = PrevUsed + UsedBytes;
		MaxBytesByClass[ClassName] = MaxBytesByClass[ClassName] + MaxBytes;
		CountByClass[ClassName] = CountByClass[ClassName] + 1;
	}
	else
	{
		UsedBytesByClass.Add(ClassName, UsedBytes);
		MaxBytesByClass.Add(ClassName, MaxBytes);
		CountByClass.Add(ClassName, 1);
	}
}

FJsonArray ClassProfiles;
int32 HighSlackClassCount = 0;

for (auto& __Pair : UsedBytesByClass)
{
	auto ClassName = __Pair.Key;
	auto UsedTotal = __Pair.Value;
	int64 MaxTotal = MaxBytesByClass[ClassName];
	int32 Instances = CountByClass[ClassName];
	int64 SlackBytes = MaxTotal - UsedTotal;
	float64 SlackPct = (MaxTotal > 0) ? (float64(SlackBytes) * 100.0 / float64(MaxTotal)) : 0.0;

	if (SlackPct > 25.0 && SlackBytes > 1024 * 1024)
	{
		HighSlackClassCount += 1;
	}

	FJsonObject Row;
	Row.SetStringField("className", ClassName);
	Row.SetNumberField("instanceCount", Instances);
	Row.SetNumberField("usedKB", float64(UsedTotal) / 1024.0);
	Row.SetNumberField("allocatedMaxKB", float64(MaxTotal) / 1024.0);
	Row.SetNumberField("slackKB", float64(SlackBytes) / 1024.0);
	Row.SetNumberField("slackPct", SlackPct);
	ClassProfiles.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("profiledLoadedAssets", ProfiledCount);
Report.SetNumberField("distinctClasses", ClassProfiles.Num());
Report.SetNumberField("highSlackClassCount", HighSlackClassCount);
Report.SetArrayField("classProfiles", ClassProfiles);

if (HighSlackClassCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "FArchiveCountMem found {} asset classes with over 25% container slack exceeding 1 MB.", HighSlackClassCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Profiled {} loaded assets across {} classes with healthy allocation slack.", ProfiledCount, ClassProfiles.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
