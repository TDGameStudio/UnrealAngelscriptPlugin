/**
 * @version v1
 * @summary Discovers registered UE Automation tests matching a prefix via FAutomationTestFramework and reports suite inventory and smoke-test coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * run-automation-test-filter-and-collect-results
 */
/**
 * @begin run-automation-test-filter-and-collect-results
 * @summary Queries FAutomationTestFramework for tests matching Angelscript.UnitTest.NativeEngine and summarizes discovered cases and execution readiness.
 * @topic CodeMode
 */
FString TestFilter = "Angelscript.UnitTest.NativeEngine";
TArray<FAutomationTestDescriptor> DiscoveredTests;
AutomationTest::FindTestsByFilter(TestFilter, DiscoveredTests);

int32 SmokeCount = 0;
int32 EditorOnlyCount = 0;
FJsonArray SampleNames;

for (int32 Index = 0; Index < DiscoveredTests.Num(); ++Index)
{
	FAutomationTestDescriptor Desc = DiscoveredTests[Index];
	if (Desc.bIsSmokeTest)
	{
		SmokeCount += 1;
	}
	if (Desc.bRequiresEditor)
	{
		EditorOnlyCount += 1;
	}
	if (SampleNames.Num() < 25)
	{
		SampleNames.AddString(Desc.FullTestPath);
	}
}

bool bFrameworkBusy = AutomationTest::IsExecutingTests();
if (DiscoveredTests.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No automation tests matched filter '{}'.", TestFilter);
}

FJsonObject Report;
Report.SetStringField("filter", TestFilter);
Report.SetNumberField("matchedTests", DiscoveredTests.Num());
Report.SetNumberField("smokeTests", SmokeCount);
Report.SetNumberField("editorContextTests", EditorOnlyCount);
Report.SetBoolField("frameworkBusy", bFrameworkBusy);
Report.SetArrayField("sampleTests", SampleNames);

UE_LOGFMT(LogAngelscript, Log, "Automation discovery for '{}': {} tests ({} smoke, busy={}).", TestFilter, DiscoveredTests.Num(), SmokeCount, bFrameworkBusy);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
