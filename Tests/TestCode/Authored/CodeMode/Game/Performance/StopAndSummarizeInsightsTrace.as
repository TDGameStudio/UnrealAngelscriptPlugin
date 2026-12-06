/**
 * @version v1
 * @summary Emit a closing bookmark, stop an active Unreal Insights trace via FTraceAuxiliary, and summarize captured trace statistics.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * stop-and-summarize-insights-trace
 */
/**
 * @begin stop-and-summarize-insights-trace
 * @summary Reads FTraceAuxiliary trace statistics, emits an end-of-session bookmark, stops tracing, and outputs destination and volume metrics.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stopping Unreal Insights trace session.");
}

bool bWasConnected = TraceAuxiliary::IsConnected();
auto TraceStats = TraceAuxiliary::GetTraceStats();
bool bStoppedCleanly = false;

if (bWasConnected)
{
	TraceAuxiliary::EmitBookmark(f"CodeMode_EndTrace_{World.GetName()}");
	bStoppedCleanly = TraceAuxiliary::Stop();
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("wasConnected", bWasConnected);
Report.SetBoolField("stoppedCleanly", bStoppedCleanly);
Report.SetStringField("traceDestination", TraceStats.DestinationPath);
Report.SetNumberField("bytesSent", TraceStats.BytesSent);
Report.SetNumberField("activeChannelCount", TraceStats.ActiveChannelCount);

Log(f"Unreal Insights stop summary: wasConnected={bWasConnected}, stopped={bStoppedCleanly}, bytesSent={TraceStats.BytesSent}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
