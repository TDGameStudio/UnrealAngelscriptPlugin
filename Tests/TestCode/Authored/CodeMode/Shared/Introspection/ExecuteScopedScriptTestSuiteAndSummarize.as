/**
 * @version v1
 * @summary Executes a scoped AngelScript unit test filter via UAngelscriptTestToolset and returns pass, fail, skip, and timing telemetry.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ScriptTestToolset
 *
 * execute-scoped-script-test-suite-and-summarize
 */
/**
 * @begin execute-scoped-script-test-suite-and-summarize
 * @summary Runs a bounded AngelScript test filter through UAngelscriptTestToolset::RunTests and aggregates failed assertions and slowest cases.
 * @topic CodeMode
 */
FString TestFilter = "Angelscript.UnitTest.NativeEngine.Smoke";
TArray<FAngelscriptTestRunResult> Results;
UAngelscriptTestToolset::RunTests(TestFilter, Results);

int32 PassedCount = 0;
int32 FailedCount = 0;
int32 SkippedCount = 0;
float32 TotalDurationMs = 0.0f;
FString SlowestTestName = "";
float32 SlowestDurationMs = 0.0f;
FJsonArray FailedCases;

for (int32 Index = 0; Index < Results.Num(); ++Index)
{
	FAngelscriptTestRunResult Res = Results[Index];
	TotalDurationMs += Res.DurationMs;

	if (Res.DurationMs > SlowestDurationMs)
	{
		SlowestDurationMs = Res.DurationMs;
		SlowestTestName = Res.TestName;
	}

	if (Res.Status == "Passed")
	{
		PassedCount += 1;
	}
	else if (Res.Status == "Skipped")
	{
		SkippedCount += 1;
	}
	else
	{
		FailedCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Script test failed: {} ({}).", Res.TestName, Res.FailureMessage);
		if (FailedCases.Num() < 25)
		{
			FJsonObject FailObj;
			FailObj.SetStringField("testName", Res.TestName);
			FailObj.SetStringField("failureMessage", Res.FailureMessage);
			FailObj.SetNumberField("durationMs", Res.DurationMs);
			FailedCases.AddObject(FailObj);
		}
	}
}

FJsonObject Report;
Report.SetStringField("filter", TestFilter);
Report.SetNumberField("executedCount", Results.Num());
Report.SetNumberField("passedCount", PassedCount);
Report.SetNumberField("failedCount", FailedCount);
Report.SetNumberField("skippedCount", SkippedCount);
Report.SetNumberField("totalDurationMs", TotalDurationMs);
Report.SetStringField("slowestTest", SlowestTestName);
Report.SetNumberField("slowestDurationMs", SlowestDurationMs);
Report.SetArrayField("failures", FailedCases);

UE_LOGFMT(LogAngelscript, Log, "Executed {} tests for '{}': {} passed, {} failed, {} skipped ({} ms).", Results.Num(), TestFilter, PassedCount, FailedCount, SkippedCount, TotalDurationMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
