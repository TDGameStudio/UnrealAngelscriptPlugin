/**
 * @version v1
 * @summary Benchmark async tick dispatch and cleanup console variables against GameThread frame timing and restore original CVar state.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * sweep-async-tick-dispatch-c-var-benchmark
 */
/**
 * @begin sweep-async-tick-dispatch-c-var-benchmark
 * @summary Toggles tick.AllowAsyncTickDispatch and tick.AllowAsyncTickCleanup while comparing GameThreadMs from PerfDebug::GetFrameTimings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for async tick dispatch benchmark.");
}

auto DispatchCVar = Console::FindCVar("tick.AllowAsyncTickDispatch");
auto CleanupCVar = Console::FindCVar("tick.AllowAsyncTickCleanup");
if (DispatchCVar == nullptr || CleanupCVar == nullptr)
{
	Throw("Required tick async dispatch CVars were not found.");
}

int32 OrigDispatch = DispatchCVar.GetInt();
int32 OrigCleanup = CleanupCVar.GetInt();

DispatchCVar.SetInt(0);
CleanupCVar.SetInt(0);
auto SerialTimings = PerfDebug::GetFrameTimings();

DispatchCVar.SetInt(1);
CleanupCVar.SetInt(1);
auto AsyncTimings = PerfDebug::GetFrameTimings();

DispatchCVar.SetInt(OrigDispatch);
CleanupCVar.SetInt(OrigCleanup);

float64 GameThreadSavingsMs = SerialTimings.GameThreadMs - AsyncTimings.GameThreadMs;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("originalAsyncDispatch", OrigDispatch);
Report.SetNumberField("originalAsyncCleanup", OrigCleanup);
Report.SetNumberField("serialGameThreadMs", SerialTimings.GameThreadMs);
Report.SetNumberField("asyncGameThreadMs", AsyncTimings.GameThreadMs);
Report.SetNumberField("gameThreadSavingsMs", GameThreadSavingsMs);

UE_LOGFMT(LogAngelscript, Log, "Async tick sweep: Serial GT={} ms vs Async GT={} ms (savings={} ms).", SerialTimings.GameThreadMs, AsyncTimings.GameThreadMs, GameThreadSavingsMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
