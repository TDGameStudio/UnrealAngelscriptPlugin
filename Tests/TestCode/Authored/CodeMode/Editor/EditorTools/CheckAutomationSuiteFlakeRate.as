/**
 * @summary Audits AutomationTestToolset coverage across Project smoke, functional, and performance suites and reports failures or slow tests.
 * @topic CodeMode, EditorTest, Editor, EditorTools, CodeModeEditor, Status:PendingBind, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin check-automation-suite-flake-rate
 * @summary Enumerates registered project automation tests, checks smoke suite coverage, and flags failed or slow-running test cases.
 * @topic CodeMode
 */
TArray<FAutomationTestDescriptor> ProjectTests;
AutomationTest::GetTestsByFilter("Project.", ProjectTests);

int32 SmokeCount = 0;
int32 FunctionalCount = 0;
int32 PerfCount = 0;
for (int32 i = 0; i < ProjectTests.Num(); ++i)
{
	if (ProjectTests[i].bIsSmokeTest)
	{
		SmokeCount += 1;
	}
	else if (ProjectTests[i].FullTestPath.Contains("Perf"))
	{
		PerfCount += 1;
	}
	else
	{
		FunctionalCount += 1;
	}
}

TArray<FAutomationTestRunResult> RunResults;
AutomationTest::RunFilterAndCollect("Project.Smoke.", RunResults);

int32 FailedCount = 0;
FJsonArray SlowOrFailedTests;

for (int32 r = 0; r < RunResults.Num(); ++r)
{
	FAutomationTestRunResult Res = RunResults[r];
	if (!Res.bPassed)
	{
		FailedCount += 1;
	}
	if (!Res.bPassed || Res.DurationSec > 5.0f)
	{
		FJsonObject Item;
		Item.SetStringField("testPath", Res.FullTestPath);
		Item.SetBoolField("passed", Res.bPassed);
		Item.SetNumberField("durationSec", Res.DurationSec);
		Item.SetNumberField("errorCount", Res.ErrorCount);
		SlowOrFailedTests.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", FailedCount == 0 && SmokeCount > 0);
Report.SetNumberField("totalProjectTests", ProjectTests.Num());
Report.SetNumberField("smokeTestCount", SmokeCount);
Report.SetNumberField("functionalTestCount", FunctionalCount);
Report.SetNumberField("perfTestCount", PerfCount);
Report.SetNumberField("executedSmokeCount", RunResults.Num());
Report.SetNumberField("failedSmokeCount", FailedCount);
Report.SetArrayField("slowOrFailedTests", SlowOrFailedTests);

UE_LOGFMT(LogAngelscript, Log, "AutomationTestToolset audit: {} project tests ({} smoke), {} smoke failures.", ProjectTests.Num(), SmokeCount, FailedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
