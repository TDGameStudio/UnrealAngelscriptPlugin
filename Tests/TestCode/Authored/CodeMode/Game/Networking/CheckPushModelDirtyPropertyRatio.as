/**
 * @version v1
 * @summary Compare Push Model dirty property marks against legacy poll-based shadow-state comparisons to find high-cost polling classes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-push-model-dirty-property-ratio
 */
/**
 * @begin check-push-model-dirty-property-ratio
 * @summary Inspect Push Model adoption and per-class shadow-state comparison CPU cost across replicated actor classes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for Push Model adoption audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is required for Push Model telemetry.");
}

TArray<FPushModelClassCoverage> CoverageList = NetDebug::GetPushModelClassCoverage(NetDriver);

int32 PushEnabledPropsTotal = 0;
int32 LegacyPolledPropsTotal = 0;
FJsonArray HighCostLegacyClasses;

for (int32 Idx = 0; Idx < CoverageList.Num(); ++Idx)
{
	FPushModelClassCoverage Cov = CoverageList[Idx];
	PushEnabledPropsTotal += Cov.PushModelPropertyCount;
	LegacyPolledPropsTotal += Cov.LegacyPolledPropertyCount;

	int32 ClassTotal = Cov.PushModelPropertyCount + Cov.LegacyPolledPropertyCount;
	float32 PushRatio = ClassTotal > 0 ? float32(Cov.PushModelPropertyCount) / float32(ClassTotal) : 1.0f;

	if (Cov.LegacyPolledPropertyCount >= 8 && Cov.ActiveInstanceCount >= 10 && PushRatio < 0.5f)
	{
		FJsonObject Item;
		Item.SetStringField("className", Cov.ClassName);
		Item.SetNumberField("activeInstances", Cov.ActiveInstanceCount);
		Item.SetNumberField("pushProps", Cov.PushModelPropertyCount);
		Item.SetNumberField("legacyPolledProps", Cov.LegacyPolledPropertyCount);
		Item.SetNumberField("pushCoverageRatio", PushRatio);
		Item.SetNumberField("shadowCompareMicrosPerFrame", Cov.ShadowCompareMicrosPerFrame);
		HighCostLegacyClasses.AddObject(Item);
	}
}

int32 GrandTotalProps = PushEnabledPropsTotal + LegacyPolledPropsTotal;
float32 OverallPushRatio = GrandTotalProps > 0 ? float32(PushEnabledPropsTotal) / float32(GrandTotalProps) : 0.0f;

FJsonObject Report;
Report.SetNumberField("evaluatedClasses", CoverageList.Num());
Report.SetNumberField("pushEnabledProperties", PushEnabledPropsTotal);
Report.SetNumberField("legacyPolledProperties", LegacyPolledPropsTotal);
Report.SetNumberField("overallPushModelRatio", OverallPushRatio);
Report.SetArrayField("highCostLegacyClasses", HighCostLegacyClasses);

UE_LOGFMT(LogAngelscript, Log, "Push Model coverage: {}/{} properties ({}%), {} high-cost polling classes.", PushEnabledPropsTotal, GrandTotalProps, OverallPushRatio * 100.0f, HighCostLegacyClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
