/**
 * @version v1
 * @summary Audits UDataRegistry cache policies and timer update frequencies to flag unbounded caches and aggressive cache thrashing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataRegistryInspect
 *
 * check-data-registry-cache-policies
 */
/**
 * @begin check-data-registry-cache-policies
 * @summary Inspects FDataRegistryCachePolicy fields and TimerUpdateFrequency on all UDataRegistry assets to surface cache misconfigurations.
 * @topic CodeMode
 */
const int32 MaxRecommendedKeptItems = 4096;
const float32 MinSafeTimerFrequency = 0.25f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAllAssets(Assets);

FJsonArray PolicyIssues;
int32 ScannedRegistries = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("DataRegistry"))
	{
		continue;
	}

	UDataRegistry Registry = Cast<UDataRegistry>(Assets[Index].GetAsset());
	if (Registry == nullptr)
	{
		continue;
	}

	ScannedRegistries += 1;
	FDataRegistryCachePolicy Policy = Registry.GetDefaultCachePolicy();

	bool bInvertedBounds = Policy.MaxNumberKept > 0 && Policy.MinNumberKept > Policy.MaxNumberKept;
	bool bUnboundedNonVolatile = !Policy.bCacheIsAlwaysVolatile && Policy.MaxNumberKept == 0 && Policy.ForceReleaseSeconds <= 0.0f;
	bool bOversizedCap = Policy.MaxNumberKept > MaxRecommendedKeptItems;
	bool bAggressiveTimer = Registry.TimerUpdateFrequency > 0.0f && Registry.TimerUpdateFrequency < MinSafeTimerFrequency;

	if (bInvertedBounds || bUnboundedNonVolatile || bOversizedCap || bAggressiveTimer)
	{
		FJsonObject Entry;
		Entry.SetStringField("registryPath", Registry.GetPathName());
		Entry.SetStringField("registryType", Registry.GetRegistryType().ToString());
		Entry.SetNumberField("minNumberKept", Policy.MinNumberKept);
		Entry.SetNumberField("maxNumberKept", Policy.MaxNumberKept);
		Entry.SetNumberField("timerUpdateFrequency", Registry.TimerUpdateFrequency);
		Entry.SetBoolField("invertedBounds", bInvertedBounds);
		Entry.SetBoolField("unboundedNonVolatile", bUnboundedNonVolatile);
		Entry.SetBoolField("oversizedCap", bOversizedCap);
		Entry.SetBoolField("aggressiveTimer", bAggressiveTimer);
		PolicyIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRegistries", ScannedRegistries);
Report.SetNumberField("policyIssueCount", PolicyIssues.Num());
Report.SetArrayField("policyIssues", PolicyIssues);

if (PolicyIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UDataRegistry cache policy anomalies across {} registries.", PolicyIssues.Num(), ScannedRegistries);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UDataRegistry assets have well-bounded cache policies and timer intervals.", ScannedRegistries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
