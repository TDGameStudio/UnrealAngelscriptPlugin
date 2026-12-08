/**
 * @version v1
 * @summary Profiles per-UEnvQueryTest scoring durations in UEnvQueryManager to pinpoint expensive trace and pathfinding tests.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EQS
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-eqs-test-scoring-timings
 */
/**
 * @begin profile-eqs-test-scoring-timings
 * @summary Aggregates UEnvQueryTest evaluation timings and flags scoring tests exceeding per-test CPU thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for EQS test scoring timing profile.");
}

UEnvQueryManager EQSManager = EQSDebug::GetQueryManager(World);
if (EQSManager == nullptr)
{
	Throw("UEnvQueryManager is not active in the current world.");
}

TArray<FEQSTestTimingEntry> TestTimings;
EQSDebug::GetTestScoringTimings(EQSManager, TestTimings);

const float32 MaxTestMs = 0.75f;
float32 TotalScoringMs = 0.0f;
FJsonArray ExpensiveTests;

for (int32 Index = 0; Index < TestTimings.Num(); ++Index)
{
	FEQSTestTimingEntry Entry = TestTimings[Index];
	TotalScoringMs += Entry.TotalExecutionMs;

	if (Entry.AvgExecutionMs > MaxTestMs || Entry.PeakExecutionMs > MaxTestMs * 2.0f)
	{
		FJsonObject Item;
		Item.SetStringField("queryTemplate", Entry.QueryTemplateName);
		Item.SetStringField("testClass", Entry.TestClassName);
		Item.SetStringField("testPurpose", Entry.TestPurposeLabel);
		Item.SetNumberField("avgMs", Entry.AvgExecutionMs);
		Item.SetNumberField("peakMs", Entry.PeakExecutionMs);
		Item.SetNumberField("itemsEvaluated", Entry.ItemsEvaluated);
		Item.SetNumberField("invocations", Entry.InvocationCount);
		ExpensiveTests.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "EQS test {} ({}) avg={} ms, peak={} ms.", Entry.TestClassName, Entry.QueryTemplateName, Entry.AvgExecutionMs, Entry.PeakExecutionMs);
	}
}

FJsonObject Report;
Report.SetNumberField("profiledTestCount", TestTimings.Num());
Report.SetNumberField("totalScoringMs", TotalScoringMs);
Report.SetNumberField("expensiveTestCount", ExpensiveTests.Num());
Report.SetArrayField("expensiveTests", ExpensiveTests);

UE_LOGFMT(LogAngelscript, Log, "EQS test timing profile: {} tests, total={} ms, {} expensive.", TestTimings.Num(), TotalScoringMs, ExpensiveTests.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
