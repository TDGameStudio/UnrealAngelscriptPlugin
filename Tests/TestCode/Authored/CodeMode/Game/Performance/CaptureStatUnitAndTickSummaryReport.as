/**
 * @version v1
 * @summary Capture live console dumpticks output alongside frame timing telemetry into a structured runtime profiling snapshot.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-stat-unit-and-tick-summary-report
 */
/**
 * @begin capture-stat-unit-and-tick-summary-report
 * @summary Executes dumpticks via Console::ExecAndCapture, counts reported tick lines, and pairs the capture with PerfDebug::GetFrameTimings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dumpticks capture.");
}

FString DumpOutput = Console::ExecAndCapture(World, "dumpticks");
TArray<FString> Lines;
DumpOutput.ParseIntoArrayLines(Lines, true);

int32 EnabledLines = 0;
int32 DisabledLines = 0;
for (int32 Idx = 0; Idx < Lines.Num(); ++Idx)
{
	FString Line = Lines[Idx];
	if (Line.Contains("enabled"))
	{
		EnabledLines += 1;
	}
	else if (Line.Contains("disabled"))
	{
		DisabledLines += 1;
	}
}

auto Timings = PerfDebug::GetFrameTimings();

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("capturedLineCount", Lines.Num());
Report.SetNumberField("enabledTickMentions", EnabledLines);
Report.SetNumberField("disabledTickMentions", DisabledLines);
Report.SetNumberField("frameTimeMs", Timings.FrameTimeMs);
Report.SetNumberField("gameThreadMs", Timings.GameThreadMs);
Report.SetNumberField("renderThreadMs", Timings.RenderThreadMs);
Report.SetNumberField("gpuTimeMs", Timings.GPUTimeMs);

UE_LOGFMT(LogAngelscript, Log, "Captured dumpticks ({} lines, {} enabled) at {} ms frame time.", Lines.Num(), EnabledLines, Timings.FrameTimeMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
