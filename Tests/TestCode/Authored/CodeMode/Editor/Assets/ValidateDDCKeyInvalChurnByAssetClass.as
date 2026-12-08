/**
 * @version v1
 * @summary Compares current asset DDC key hashes against a saved baseline file to pinpoint which asset classes suffered DDC invalidation churn after a code change.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DerivedDataCache
 *
 * validate-ddc-key-inval-churn-by-asset-class
 */
/**
 * @begin validate-ddc-key-inval-churn-by-asset-class
 * @summary Computes current primary DDC keys for sampled /Game/ assets, diffs them against a baseline snapshot on disk, and aggregates invalidation churn per UClass.
 * @topic CodeMode
 */
FString BaselinePath = FPaths::ProjectSavedDir() + "AgentTemp/ddc_key_baseline.txt";
TMap<FString, FString> BaselineKeys;

FString RawBaseline;
bool bHasBaseline = FFileHelper::LoadFileToString(RawBaseline, BaselinePath);
if (bHasBaseline && !RawBaseline.IsEmpty())
{
	TArray<FString> Lines;
	RawBaseline.ParseIntoArrayLines(Lines, true);
	for (int32 i = 0; i < Lines.Num(); ++i)
	{
		TArray<FString> Parts;
		Lines[i].ParseIntoArray(Parts, "|", false);
		if (Parts.Num() >= 2)
		{
			BaselineKeys.Add(Parts[0], Parts[1]);
		}
	}
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TMap<FString, int32> ChangedByClass;
TMap<FString, int32> TotalByClass;
FString NewSnapshotContent;
int32 ChangedCount = 0;
int32 NewAssetCount = 0;
int32 SampledCount = 0;

for (int32 Index = 0; Index < Assets.Num() && SampledCount < 500; ++Index)
{
	FString AssetPath = FString::Format("{}", Assets[Index].GetSoftObjectPath());
	FString ClassName = FString::Format("{}", Assets[Index].AssetClassPath.AssetName);
	FString CurrentKey;
	if (!DDCAudit::ComputePrimaryAssetDDCKey(Assets[Index], CurrentKey) || CurrentKey.IsEmpty())
	{
		continue;
	}
	SampledCount += 1;
	NewSnapshotContent += FString::Format("{}|{}\n", AssetPath, CurrentKey);

	int32 ClassTotal = 0;
	if (TotalByClass.Find(ClassName, ClassTotal))
	{
		TotalByClass[ClassName] = ClassTotal + 1;
	}
	else
	{
		TotalByClass.Add(ClassName, 1);
	}

	FString PrevKey;
	if (!BaselineKeys.Find(AssetPath, PrevKey))
	{
		NewAssetCount += 1;
	}
	else if (!PrevKey.Equals(CurrentKey, ESearchCase::CaseSensitive))
	{
		ChangedCount += 1;
		int32 PrevChanged = 0;
		if (ChangedByClass.Find(ClassName, PrevChanged))
		{
			ChangedByClass[ClassName] = PrevChanged + 1;
		}
		else
		{
			ChangedByClass.Add(ClassName, 1);
		}
	}
}

if (!bHasBaseline)
{
	FFileHelper::SaveStringToFile(NewSnapshotContent, BaselinePath);
}

FJsonObject ChurnByClassJson;
for (auto& __Pair : ChangedByClass)
{
	auto ClsName = __Pair.Key;
	auto ClsChanged = __Pair.Value;
	int32 ClsTotal = TotalByClass[ClsName];
	FJsonObject ClsObj;
	ClsObj.SetNumberField("invalidatedCount", ClsChanged);
	ClsObj.SetNumberField("sampledCount", ClsTotal);
	ClsObj.SetNumberField("invalidationPct", (ClsTotal > 0) ? (float64(ClsChanged) * 100.0 / float64(ClsTotal)) : 0.0);
	ChurnByClassJson.SetObjectField(ClsName, ClsObj);
}

FJsonObject Report;
Report.SetBoolField("baselineExisted", bHasBaseline);
Report.SetStringField("baselinePath", BaselinePath);
Report.SetNumberField("sampledAssets", SampledCount);
Report.SetNumberField("invalidatedKeyCount", ChangedCount);
Report.SetNumberField("newAssetCount", NewAssetCount);
Report.SetObjectField("churnByClass", ChurnByClassJson);

if (!bHasBaseline)
{
	UE_LOGFMT(LogAngelscript, Log, "Created initial DDC key baseline with {} assets at {}.", SampledCount, BaselinePath);
}
else if (ChangedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DDC churn audit detected {} invalidated asset keys out of {} sampled assets.", ChangedCount, SampledCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero DDC key invalidations detected across {} sampled assets against baseline.", SampledCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
