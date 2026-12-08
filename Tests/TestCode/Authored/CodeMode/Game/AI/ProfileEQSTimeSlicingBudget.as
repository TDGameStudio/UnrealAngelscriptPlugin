/**
 * @version v1
 * @summary Evaluates UEnvQueryManager MaxAllowedTestingTime budget utilization to detect EQS time-slice overruns and starvation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 *
 * profile-eqs-time-slicing-budget
 */
/**
 * @begin profile-eqs-time-slicing-budget
 * @summary Compares UEnvQueryManager configured time-slicing budget against actual per-frame execution time and deferred queue count.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EQS time-slicing budget audit.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not available in the current world.");
}

FEQSTimeSlicingStats Stats = EQSDebug::GetTimeSlicingStats(EQSManager);

float32 UtilizationRatio = Stats.MaxAllowedTestingTimeMs > 0.0f
	? Stats.LastFrameTestingTimeMs / Stats.MaxAllowedTestingTimeMs
	: 0.0f;

bool bBudgetOverrun = Stats.MaxAllowedTestingTimeMs > 0.0f && Stats.LastFrameTestingTimeMs > Stats.MaxAllowedTestingTimeMs * 1.25f;
bool bStarvationRisk = Stats.DeferredQueriesCount > 16;

if (bBudgetOverrun)
{
	UE_LOGFMT(LogAngelscript, Warning, "EQS time-slice overrun: used {} ms vs budget {} ms.", Stats.LastFrameTestingTimeMs, Stats.MaxAllowedTestingTimeMs);
}
if (bStarvationRisk)
{
	UE_LOGFMT(LogAngelscript, Warning, "EQS scheduler has {} deferred queries waiting for next frame time-slice.", Stats.DeferredQueriesCount);
}

FJsonObject Report;
Report.SetNumberField("maxAllowedTestingTimeMs", Stats.MaxAllowedTestingTimeMs);
Report.SetNumberField("lastFrameTestingTimeMs", Stats.LastFrameTestingTimeMs);
Report.SetNumberField("rollingAvgTestingTimeMs", Stats.RollingAvgTestingTimeMs);
Report.SetNumberField("utilizationRatio", UtilizationRatio);
Report.SetNumberField("completedThisFrame", Stats.CompletedQueriesThisFrame);
Report.SetNumberField("deferredQueries", Stats.DeferredQueriesCount);
Report.SetBoolField("budgetOverrun", bBudgetOverrun);
Report.SetBoolField("starvationRisk", bStarvationRisk);

UE_LOGFMT(LogAngelscript, Log, "EQS time-slicing audit: {}/{} ms ({}%), deferred={}.", Stats.LastFrameTestingTimeMs, Stats.MaxAllowedTestingTimeMs, UtilizationRatio * 100.0f, Stats.DeferredQueriesCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
