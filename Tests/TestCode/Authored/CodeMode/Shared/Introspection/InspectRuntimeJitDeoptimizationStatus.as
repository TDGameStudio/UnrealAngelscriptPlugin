/**
 * @version v1
 * @summary Inspects RuntimeJIT compilation coverage, interpreter fallback counts, and deoptimization bailout reasons via UAngelscriptInspectionToolset.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeJit
 * @topic Cap:ClangAutoBind
 *
 * inspect-runtime-jit-deoptimization-status
 */
/**
 * @begin inspect-runtime-jit-deoptimization-status
 * @summary Queries UAngelscriptInspectionToolset::GetRuntimeJitStats to compute JIT tier-up coverage and list functions deoptimized to interpreter.
 * @topic CodeMode
 */
FAngelscriptRuntimeJitStats JitStats;
bool bJitEnabled = UAngelscriptInspectionToolset::GetRuntimeJitStats(JitStats);

TArray<FAngelscriptJitDeoptRecord> DeoptRecords;
UAngelscriptInspectionToolset::GetRuntimeJitDeoptRecords(DeoptRecords);

TMap<FString, int32> ReasonCounts;
FJsonArray DeoptSamples;

for (int32 Index = 0; Index < DeoptRecords.Num(); ++Index)
{
	FString Reason = DeoptRecords[Index].BailoutReason;
	int32 Prev = ReasonCounts.Contains(Reason) ? ReasonCounts[Reason] : 0;
	ReasonCounts.Add(Reason, Prev + 1);

	if (DeoptSamples.Num() < 30)
	{
		FJsonObject Entry;
		Entry.SetStringField("moduleName", DeoptRecords[Index].ModuleName);
		Entry.SetStringField("functionName", DeoptRecords[Index].FunctionName);
		Entry.SetStringField("reason", Reason);
		Entry.SetNumberField("deoptCount", DeoptRecords[Index].DeoptCount);
		DeoptSamples.AddObject(Entry);
	}
}

FJsonArray ReasonHistogram;
for (auto ReasonName, auto Count : ReasonCounts)
{
	FJsonObject Bucket;
	Bucket.SetStringField("reason", ReasonName);
	Bucket.SetNumberField("count", Count);
	ReasonHistogram.AddObject(Bucket);
}

int32 TotalFunctions = JitStats.JitCompiledFunctions + JitStats.InterpreterFallbackFunctions;
float32 JitCoverage = TotalFunctions > 0 ? float32(JitStats.JitCompiledFunctions) / float32(TotalFunctions) : 0.0f;

FJsonObject Report;
Report.SetBoolField("jitEnabled", bJitEnabled);
Report.SetNumberField("jitCompiledFunctions", JitStats.JitCompiledFunctions);
Report.SetNumberField("interpreterFallbackFunctions", JitStats.InterpreterFallbackFunctions);
Report.SetNumberField("jitCoverageRatio", JitCoverage);
Report.SetNumberField("totalDeoptRecords", DeoptRecords.Num());
Report.SetArrayField("bailoutReasons", ReasonHistogram);
Report.SetArrayField("deoptSamples", DeoptSamples);

Log(f"RuntimeJIT status: enabled={bJitEnabled}, compiled={JitStats.JitCompiledFunctions}, fallback={JitStats.InterpreterFallbackFunctions}, deopts={DeoptRecords.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
