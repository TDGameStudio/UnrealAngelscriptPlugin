/**
 * @summary Emit a closing bookmark, stop an active Unreal Insights trace via FTraceAuxiliary, and summarize captured trace statistics.
 * @topic CodeMode, GameTest, Game, Performance, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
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
	TraceAuxiliary::EmitBookmark(FString::Format("CodeMode_EndTrace_{}", World.GetName()));
	bStoppedCleanly = TraceAuxiliary::Stop();
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("wasConnected", bWasConnected);
Report.SetBoolField("stoppedCleanly", bStoppedCleanly);
Report.SetStringField("traceDestination", TraceStats.DestinationPath);
Report.SetNumberField("bytesSent", TraceStats.BytesSent);
Report.SetNumberField("activeChannelCount", TraceStats.ActiveChannelCount);

UE_LOGFMT(LogAngelscript, Log, "Unreal Insights stop summary: wasConnected={}, stopped={}, bytesSent={}.", bWasConnected, bStoppedCleanly, TraceStats.BytesSent);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
