/**
 * @version v1
 * @summary Profiles UMassProcessor execution timings across simulation phases and identifies processors exceeding frame time budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-mass-processor-tick-timings
 */
/**
 * @begin profile-mass-processor-tick-timings
 * @summary Queries UMassSimulationSubsystem phase execution metrics and reports slow Mass processors exceeding the millisecond budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass processor timing profile.");
}

UMassSimulationSubsystem SimSubsystem = MassDebug::GetSimulationSubsystem(World);
if (SimSubsystem == nullptr)
{
	Throw("UMassSimulationSubsystem is not active in the current world.");
}

TArray<FMassProcessorTimingInfo> Timings;
MassDebug::GetProcessorTimings(SimSubsystem, Timings);

const float32 BudgetMs = 1.5f;
float32 TotalMassCpuMs = 0.0f;
FJsonArray SlowProcessors;
TMap<FString, float32> PhaseTotalsMs;

for (int32 Index = 0; Index < Timings.Num(); ++Index)
{
	FMassProcessorTimingInfo Entry = Timings[Index];
	TotalMassCpuMs += Entry.LastExecutionMs;

	float32 PrevPhaseMs = 0.0f;
	if (PhaseTotalsMs.Find(Entry.ProcessingPhaseName, PrevPhaseMs))
	{
		PhaseTotalsMs[Entry.ProcessingPhaseName] = PrevPhaseMs + Entry.LastExecutionMs;
	}
	else
	{
		PhaseTotalsMs.Add(Entry.ProcessingPhaseName, Entry.LastExecutionMs);
	}

	if (Entry.LastExecutionMs > BudgetMs)
	{
		FJsonObject SlowObj;
		SlowObj.SetStringField("processorClass", Entry.ProcessorClassName);
		SlowObj.SetStringField("phase", Entry.ProcessingPhaseName);
		SlowObj.SetNumberField("lastExecutionMs", Entry.LastExecutionMs);
		SlowObj.SetNumberField("rollingAvgMs", Entry.RollingAvgMs);
		SlowObj.SetNumberField("matchedEntities", Entry.MatchedEntityCount);
		SlowObj.SetBoolField("runsOnGameThread", Entry.bRequiresGameThreadExecution);
		SlowProcessors.AddObject(SlowObj);
		UE_LOGFMT(LogAngelscript, Warning, "Mass processor {} took {} ms on {} entities.", Entry.ProcessorClassName, Entry.LastExecutionMs, Entry.MatchedEntityCount);
	}
}

FJsonObject PhaseSummary;
for (auto& __Pair : PhaseTotalsMs)
{
	auto PhaseName = __Pair.Key;
	auto PhaseMs = __Pair.Value;
	PhaseSummary.SetNumberField(PhaseName, PhaseMs);
}

FJsonObject Report;
Report.SetNumberField("processorCount", Timings.Num());
Report.SetNumberField("totalMassCpuMs", TotalMassCpuMs);
Report.SetNumberField("slowProcessorCount", SlowProcessors.Num());
Report.SetObjectField("phaseTotalsMs", PhaseSummary);
Report.SetArrayField("slowProcessors", SlowProcessors);

UE_LOGFMT(LogAngelscript, Log, "Mass processor profile: {} processors, total={} ms, slow={}.", Timings.Num(), TotalMassCpuMs, SlowProcessors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
