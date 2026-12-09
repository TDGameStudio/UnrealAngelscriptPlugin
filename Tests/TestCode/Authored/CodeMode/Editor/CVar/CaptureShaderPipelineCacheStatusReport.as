/**
 * @version v1
 * @summary Captures r.ShaderPipelineCache.Report output via ExecAndCapture to audit PSO precache hit rates and runtime hitching misses.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-shader-pipeline-cache-status-report
 */
/**
 * @begin capture-shader-pipeline-cache-status-report
 * @summary Runs r.ShaderPipelineCache.Report via Console::ExecAndCapture and parses precompiled PSO count, remaining jobs, and runtime misses.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for PSO cache inspection.");
}

FString PsoRaw = Console::ExecAndCapture(World, "r.ShaderPipelineCache.Report");
TArray<FString> Lines;
PsoRaw.ParseIntoArrayLines(Lines, true);

int32 PrecompiledCount = 0;
int32 RemainingCount = 0;
int32 RuntimeMissCount = 0;
FString BatchMode = "Unknown";

for (int32 Index = 0; Index < Lines.Num(); ++Index)
{
	FString Line = Lines[Index].TrimStartAndEnd();
	int32 ColonPos = Line.Find(":");
	if (ColonPos <= 0)
	{
		continue;
	}

	FString ValuePart = Line.Mid(ColonPos + 1).TrimStartAndEnd();
	if (Line.Contains("Precompiled"))
	{
		PrecompiledCount = String::Conv_StringToInt(ValuePart);
	}
	else if (Line.Contains("Remaining"))
	{
		RemainingCount = String::Conv_StringToInt(ValuePart);
	}
	else if (Line.Contains("Miss"))
	{
		RuntimeMissCount = String::Conv_StringToInt(ValuePart);
	}
	else if (Line.Contains("BatchMode"))
	{
		BatchMode = ValuePart;
	}
}

if (RuntimeMissCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "ShaderPipelineCache recorded {} runtime PSO misses; capture a fresh .rec.upipelinecache.", RuntimeMissCount);
}

FJsonObject Report;
Report.SetNumberField("precompiledPsoCount", PrecompiledCount);
Report.SetNumberField("remainingPsoJobs", RemainingCount);
Report.SetNumberField("runtimePsoMisses", RuntimeMissCount);
Report.SetStringField("batchMode", BatchMode);
Report.SetBoolField("hasPendingWork", RemainingCount > 0);

UE_LOGFMT(LogAngelscript, Log, "PSO cache report: precompiled={}, remaining={}, misses={}, mode={}.", PrecompiledCount, RemainingCount, RuntimeMissCount, BatchMode);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
