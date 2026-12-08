/**
 * @version v1
 * @summary Analyzes inclusive versus exclusive memory footprints of loaded character and environment assets using FObjectMemoryAnalyzer to expose shared subobject double-counting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SerializationMemory
 *
 * analyze-loaded-asset-memory-object-memory
 */
/**
 * @begin analyze-loaded-asset-memory-object-memory
 * @summary Runs FObjectMemoryAnalyzer across loaded assets under /Game/Characters and /Game/Environment and flags assets whose inclusive footprint exceeds 16 MB or 4x their exclusive size.
 * @topic CodeMode
 */
const int64 InclusiveWarnBytes = 16 * 1024 * 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);
TArray<FAssetData> EnvAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), EnvAssets, true);
Assets.Append(EnvAssets);

FJsonArray HeavyAssets;
int32 LoadedCount = 0;
int64 TotalExclusiveBytes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (!Assets[Index].IsAssetLoaded())
	{
		continue;
	}

	UObject LoadedObj = Assets[Index].GetAsset();
	if (LoadedObj == nullptr)
	{
		continue;
	}
	LoadedCount += 1;

	FObjectMemoryAnalyzer Analyzer(EObjectMemoryAnalyzerFlags::Default);
	Analyzer.AnalyzeObject(LoadedObj);

	int64 ExclusiveBytes = Analyzer.GetExclusiveMemoryUsage();
	int64 InclusiveBytes = Analyzer.GetInclusiveMemoryUsage();
	TotalExclusiveBytes += ExclusiveBytes;

	float64 SharedRatio = (ExclusiveBytes > 0) ? (float64(InclusiveBytes) / float64(ExclusiveBytes)) : 0.0;
	if (InclusiveBytes > InclusiveWarnBytes || SharedRatio > 4.0)
	{
		FJsonObject Item;
		Item.SetStringField("assetPath", LoadedObj.GetPathName());
		Item.SetStringField("assetClass", LoadedObj.GetClass().GetName());
		Item.SetNumberField("exclusiveMB", float64(ExclusiveBytes) / (1024.0 * 1024.0));
		Item.SetNumberField("inclusiveMB", float64(InclusiveBytes) / (1024.0 * 1024.0));
		Item.SetNumberField("inclusiveToExclusiveRatio", SharedRatio);
		HeavyAssets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("candidateAssets", Assets.Num());
Report.SetNumberField("loadedAssetsAnalyzed", LoadedCount);
Report.SetNumberField("totalExclusiveMB", float64(TotalExclusiveBytes) / (1024.0 * 1024.0));
Report.SetNumberField("heavyAssetCount", HeavyAssets.Num());
Report.SetArrayField("heavyAssets", HeavyAssets);

if (HeavyAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "FObjectMemoryAnalyzer flagged {} loaded assets with high inclusive footprint or heavy shared-reference fan-out.", HeavyAssets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Analyzed {} loaded assets totaling {} MB exclusive memory with no outliers.", LoadedCount, TotalExclusiveBytes / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
