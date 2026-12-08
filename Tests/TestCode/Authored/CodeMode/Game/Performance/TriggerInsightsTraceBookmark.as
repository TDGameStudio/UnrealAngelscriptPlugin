/**
 * @version v1
 * @summary Programmatically start or verify an Unreal Insights trace session via FTraceAuxiliary and emit a named diagnostic bookmark.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * trigger-insights-trace-bookmark
 */
/**
 * @begin trigger-insights-trace-bookmark
 * @summary Ensures FTraceAuxiliary is connected with cpu, frame, and counters channels, emits a world-scoped bookmark, and reports trace state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Unreal Insights trace bookmark session.");
}

bool bWasConnected = TraceAuxiliary::IsConnected();
bool bStartedNow = false;
FString Channels = "cpu,frame,counters,bookmark,loadtime";

if (!bWasConnected)
{
	bStartedNow = TraceAuxiliary::StartToFile("Saved/Profiling/CodeMode_TickGraphCapture.utrace", Channels);
}

bool bIsConnectedNow = TraceAuxiliary::IsConnected();
FString BookmarkLabel = FString::Format("CodeMode_Bookmark_{}", World.GetName());
if (bIsConnectedNow)
{
	TraceAuxiliary::EmitBookmark(BookmarkLabel);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("wasAlreadyConnected", bWasConnected);
Report.SetBoolField("startedNewTrace", bStartedNow);
Report.SetBoolField("isConnectedNow", bIsConnectedNow);
Report.SetStringField("channels", Channels);
Report.SetStringField("emittedBookmark", bIsConnectedNow ? BookmarkLabel : "None");

UE_LOGFMT(LogAngelscript, Log, "Unreal Insights trace: connected={}, startedNew={}, bookmark={}.", bIsConnectedNow, bStartedNow, BookmarkLabel);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
