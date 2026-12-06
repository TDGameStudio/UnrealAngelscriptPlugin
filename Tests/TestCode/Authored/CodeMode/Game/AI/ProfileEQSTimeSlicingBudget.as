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
	Warning(f"EQS time-slice overrun: used {Stats.LastFrameTestingTimeMs} ms vs budget {Stats.MaxAllowedTestingTimeMs} ms.");
}
if (bStarvationRisk)
{
	Warning(f"EQS scheduler has {Stats.DeferredQueriesCount} deferred queries waiting for next frame time-slice.");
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

Log(f"EQS time-slicing audit: {Stats.LastFrameTestingTimeMs}/{Stats.MaxAllowedTestingTimeMs} ms ({UtilizationRatio * 100.0f}%), deferred={Stats.DeferredQueriesCount}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
