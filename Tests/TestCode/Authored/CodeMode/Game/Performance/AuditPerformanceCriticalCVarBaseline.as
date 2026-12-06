/**
 * @version v1
 * @summary Audit performance-critical frame rate, sync, streaming pool, and async tick dispatch console variables against production defaults.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Profiling
 *
 * audit-performance-critical-cvar-baseline
 */
/**
 * @begin audit-performance-critical-cvar-baseline
 * @summary Reads core runtime performance FConsoleVariable settings and flags non-production overrides that skew frame profiling.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for performance CVar baseline audit.");
}

FConsoleVariable MaxFpsCVar("t.MaxFPS");
FConsoleVariable VSyncCVar("r.VSync");
FConsoleVariable ScreenPctCVar("r.ScreenPercentage");
FConsoleVariable PoolSizeCVar("r.Streaming.PoolSize");
FConsoleVariable AsyncTickCVar("tick.AllowAsyncTickDispatch");
FConsoleVariable AsyncCleanupCVar("tick.AllowAsyncTickCleanup");

float32 MaxFps = MaxFpsCVar.GetFloat();
int32 VSync = VSyncCVar.GetInt();
float32 ScreenPct = ScreenPctCVar.GetFloat();
int32 PoolSizeMB = PoolSizeCVar.GetInt();
int32 AsyncTick = AsyncTickCVar.GetInt();
int32 AsyncCleanup = AsyncCleanupCVar.GetInt();

FJsonArray Warnings;
if (VSync != 0)
{
	Warnings.AddString("r.VSync is enabled and may cap GPU profiling measurements.");
}
if (MaxFps > 0.0f && MaxFps < 60.0f)
{
	Warnings.AddString("t.MaxFPS is capped below 60 FPS.");
}
if (ScreenPct > 100.0f)
{
	Warnings.AddString("r.ScreenPercentage exceeds 100 percent supersampling.");
}
if (AsyncTick == 0)
{
	Warnings.AddString("tick.AllowAsyncTickDispatch is disabled, forcing serial tick dispatch.");
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("maxFps", MaxFps);
Report.SetNumberField("vsync", VSync);
Report.SetNumberField("screenPercentage", ScreenPct);
Report.SetNumberField("streamingPoolSizeMB", PoolSizeMB);
Report.SetNumberField("allowAsyncTickDispatch", AsyncTick);
Report.SetNumberField("allowAsyncTickCleanup", AsyncCleanup);
Report.SetNumberField("warningCount", Warnings.Num());
Report.SetArrayField("warnings", Warnings);

Log(f"Perf CVar baseline: MaxFPS={MaxFps}, VSync={VSync}, ScreenPct={ScreenPct}, PoolMB={PoolSizeMB}, Warnings={Warnings.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
