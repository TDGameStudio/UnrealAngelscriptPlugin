/**
 * @version v1
 * @summary Quantify the percentage of GameThread time consumed by TickGraph execution versus Slate UI updates using engine stat groups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-slate-and-game-thread-share
 */
/**
 * @begin profile-slate-and-game-thread-share
 * @summary Combines PerfDebug::GetFrameTimings with STATGROUP_Tickables and STATGROUP_Slate timings to break down GameThread utilization.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameThread tick and Slate share audit.");
}

auto Timings = PerfDebug::GetFrameTimings();
auto TickGroupStats = PerfDebug::GetStatGroupTimings("STATGROUP_Tickables");
auto SlateGroupStats = PerfDebug::GetStatGroupTimings("STATGROUP_Slate");

float64 TickTotalMs = TickGroupStats.InclusiveMs;
float64 SlateTotalMs = SlateGroupStats.InclusiveMs;
float64 GtMs = Timings.GameThreadMs > 0.01 ? Timings.GameThreadMs : 0.01;

float64 TickSharePct = (TickTotalMs / GtMs) * 100.0;
float64 SlateSharePct = (SlateTotalMs / GtMs) * 100.0;
float64 OtherGtMs = Timings.GameThreadMs - TickTotalMs - SlateTotalMs;
if (OtherGtMs < 0.0)
{
	OtherGtMs = 0.0;
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("gameThreadMs", Timings.GameThreadMs);
Report.SetNumberField("tickablesMs", TickTotalMs);
Report.SetNumberField("tickablesSharePct", TickSharePct);
Report.SetNumberField("slateMs", SlateTotalMs);
Report.SetNumberField("slateSharePct", SlateSharePct);
Report.SetNumberField("otherGameThreadMs", OtherGtMs);
Report.SetBoolField("slateHeavyWarning", SlateSharePct > 25.0);
Report.SetBoolField("tickHeavyWarning", TickSharePct > 55.0);

UE_LOGFMT(LogAngelscript, Log, "GameThread breakdown ({} ms): Tickables={} ms ({}%), Slate={} ms ({}%).", Timings.GameThreadMs, TickTotalMs, TickSharePct, SlateTotalMs, SlateSharePct);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
