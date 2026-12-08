/**
 * @version v1
 * @summary Converts frame budget ceilings into FTimespan intervals and reports exact over-budget frame timing deltas.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DeterministicReporting
 *
 * compute-elapsed-frame-budget-timespan-metrics
 */
/**
 * @begin compute-elapsed-frame-budget-timespan-metrics
 * @summary Compares simulated frame durations against a 16.67ms FTimespan ceiling and aggregates overrun totals cleanly.
 * @topic CodeMode
 */
FTimespan TargetBudget = FTimespan::FromMilliseconds(16.67);
TArray<float64> FrameDurationsMs;
FrameDurationsMs.Add(11.20);
FrameDurationsMs.Add(15.95);
FrameDurationsMs.Add(18.40);
FrameDurationsMs.Add(24.10);
FrameDurationsMs.Add(16.66);
FrameDurationsMs.Add(33.50);

int32 OverBudgetCount = 0;
float64 TotalOverrunMs = 0.0;
float64 WorstOverrunMs = 0.0;

for (int32 Index = 0; Index < FrameDurationsMs.Num(); ++Index)
{
	FTimespan FrameSpan = FTimespan::FromMilliseconds(FrameDurationsMs[Index]);
	if (FrameSpan.GetTicks() > TargetBudget.GetTicks())
	{
		OverBudgetCount += 1;
		FTimespan Overrun = FrameSpan - TargetBudget;
		float64 OverrunMs = Overrun.GetTotalMilliseconds();
		TotalOverrunMs += OverrunMs;
		if (OverrunMs > WorstOverrunMs)
		{
			WorstOverrunMs = OverrunMs;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("frameCount", FrameDurationsMs.Num());
Report.SetNumberField("budgetMs", TargetBudget.GetTotalMilliseconds());
Report.SetNumberField("overBudgetCount", OverBudgetCount);
Report.SetNumberField("totalOverrunMs", TotalOverrunMs);
Report.SetNumberField("worstOverrunMs", WorstOverrunMs);

UE_LOGFMT(LogAngelscript, Log, "Frame budget timespan check: {}/{} frames exceeded {}ms.", OverBudgetCount, FrameDurationsMs.Num(), TargetBudget.GetTotalMilliseconds());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
