/**
 * @version v1
 * @summary Audit Gameplay Ability System FPredictionKey rejection and catch-up rates across active AbilitySystemComponents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-gas-prediction-key-rejection-rate
 */
/**
 * @begin profile-gas-prediction-key-rejection-rate
 * @summary Query GAS FScopedPredictionWindow and FPredictionKey telemetry to surface abilities with frequent client-side rollbacks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for GAS prediction key rejection audit.");
}

const float32 HighRejectionRatePercent = 10.0f;
TArray<FGasPredictionKeyStat> AbilityStats = GASDebug::GetPredictionKeyStats(World);

int32 TotalPredictedActivations = 0;
int32 TotalRejectedKeys = 0;
int32 TotalCaughtUpKeys = 0;
FJsonArray MispredictedAbilities;

for (int32 AIdx = 0; AIdx < AbilityStats.Num(); ++AIdx)
{
	FGasPredictionKeyStat Stat = AbilityStats[AIdx];
	TotalPredictedActivations += Stat.TotalPredictedCount;
	TotalRejectedKeys += Stat.RejectedKeyCount;
	TotalCaughtUpKeys += Stat.CaughtUpKeyCount;

	float32 RejectPercent = Stat.TotalPredictedCount > 0
		? (float32(Stat.RejectedKeyCount) * 100.0f) / float32(Stat.TotalPredictedCount)
		: 0.0f;

	if (Stat.TotalPredictedCount >= 5 && RejectPercent >= HighRejectionRatePercent)
	{
		FJsonObject Item;
		Item.SetStringField("abilityClass", Stat.AbilityClassName);
		Item.SetNumberField("predictedCount", Stat.TotalPredictedCount);
		Item.SetNumberField("rejectedCount", Stat.RejectedKeyCount);
		Item.SetNumberField("caughtUpCount", Stat.CaughtUpKeyCount);
		Item.SetNumberField("rejectionRatePercent", RejectPercent);
		Item.SetStringField("topRejectionReason", Stat.MostCommonRejectionReason);
		MispredictedAbilities.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("trackedAbilities", AbilityStats.Num());
Report.SetNumberField("totalPredictedActivations", TotalPredictedActivations);
Report.SetNumberField("totalRejectedKeys", TotalRejectedKeys);
Report.SetNumberField("totalCaughtUpKeys", TotalCaughtUpKeys);
Report.SetArrayField("highRejectionAbilities", MispredictedAbilities);

UE_LOGFMT(LogAngelscript, Log, "GAS prediction keys: {}/{} rejected ({} caught up); {} abilities above {}%.", TotalRejectedKeys, TotalPredictedActivations, TotalCaughtUpKeys, MispredictedAbilities.Num(), HighRejectionRatePercent);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
