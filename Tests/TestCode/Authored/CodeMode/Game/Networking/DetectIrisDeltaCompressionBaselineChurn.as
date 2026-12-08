/**
 * @version v1
 * @summary Detect Iris delta compression baseline cache churn and low hit-rate classes wasting serialization bandwidth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-iris-delta-compression-baseline-churn
 */
/**
 * @begin detect-iris-delta-compression-baseline-churn
 * @summary Inspect Iris FDeltaCompressionBaselineManager stats per class to flag low delta hit ratios and excessive baseline invalidations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris delta compression audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	Throw("Iris UReplicationSystem is not active on this world.");
}

const float32 MinHealthyHitRatio = 0.65f;
TArray<FIrisDeltaCompressionClassStat> ClassStats = IrisDebug::GetDeltaCompressionStats(RepSystem);

int32 TotalBaselineMemoryBytes = 0;
int32 TotalInvalidations = 0;
FJsonArray ChurningClasses;

for (int32 Idx = 0; Idx < ClassStats.Num(); ++Idx)
{
	FIrisDeltaCompressionClassStat Stat = ClassStats[Idx];
	TotalBaselineMemoryBytes += Stat.BaselineMemoryBytes;
	TotalInvalidations += Stat.BaselineInvalidationCount;

	int32 TotalAttempts = Stat.DeltaHitCount + Stat.FullStateFallbackCount;
	float32 HitRatio = TotalAttempts > 0 ? float32(Stat.DeltaHitCount) / float32(TotalAttempts) : 1.0f;

	if (TotalAttempts >= 20 && (HitRatio < MinHealthyHitRatio || Stat.BaselineInvalidationCount > 50))
	{
		FJsonObject Item;
		Item.SetStringField("className", Stat.ClassName);
		Item.SetNumberField("deltaHits", Stat.DeltaHitCount);
		Item.SetNumberField("fullStateFallbacks", Stat.FullStateFallbackCount);
		Item.SetNumberField("hitRatio", HitRatio);
		Item.SetNumberField("invalidations", Stat.BaselineInvalidationCount);
		Item.SetNumberField("baselineMemoryKB", float32(Stat.BaselineMemoryBytes) / 1024.0f);
		ChurningClasses.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("deltaCompressedClasses", ClassStats.Num());
Report.SetNumberField("totalBaselineMemoryKB", float32(TotalBaselineMemoryBytes) / 1024.0f);
Report.SetNumberField("totalBaselineInvalidations", TotalInvalidations);
Report.SetArrayField("churningClasses", ChurningClasses);

UE_LOGFMT(LogAngelscript, Log, "Iris delta compression: {} classes, {} KB baselines, {} low-hit-rate classes.", ClassStats.Num(), float32(TotalBaselineMemoryBytes) / 1024.0f, ChurningClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
