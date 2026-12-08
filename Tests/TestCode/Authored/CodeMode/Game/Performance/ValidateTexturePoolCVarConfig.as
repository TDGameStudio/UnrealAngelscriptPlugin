/**
 * @version v1
 * @summary Audit runtime Texture Streaming console variable configuration for dangerous shipping overrides such as FullyLoadUsedTextures.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeCVar
 *
 * validate-texture-pool-c-var-config
 */
/**
 * @begin validate-texture-pool-c-var-config
 * @summary Reads r.Streaming.* console variables via FConsoleVariable to catch misconfigured pool sizes, boost factors, or disabled streaming.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for texture streaming CVar configuration audit.");
}

int32 PoolSizeMB = FConsoleVariable("r.Streaming.PoolSize", 1000).GetInt();
int32 LimitToVram = FConsoleVariable("r.Streaming.LimitPoolSizeToVRAM", 1).GetInt();
float32 Boost = FConsoleVariable("r.Streaming.Boost", 1.0f).GetFloat();
int32 MaxTempMB = FConsoleVariable("r.Streaming.MaxTempMemoryAllowed", 50).GetInt();
int32 FullyLoadUsed = FConsoleVariable("r.Streaming.FullyLoadUsedTextures", 0).GetInt();
int32 DropMips = FConsoleVariable("r.Streaming.DropMips", 0).GetInt();

FJsonArray Issues;
if (FullyLoadUsed != 0)
{
	Issues.AddString("r.Streaming.FullyLoadUsedTextures is enabled, disabling mip streaming and risking OOM.");
}
if (PoolSizeMB <= 0)
{
	Issues.AddString("r.Streaming.PoolSize is 0 (unlimited), which can cause GPU VRAM oversubscription.");
}
if (Boost > 1.5f)
{
	Issues.AddString("r.Streaming.Boost exceeds 1.5, inflating wanted mip resolutions beyond budget.");
}
if (LimitToVram == 0)
{
	Issues.AddString("r.Streaming.LimitPoolSizeToVRAM is disabled on runtime session.");
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("poolSizeMB", PoolSizeMB);
Report.SetBoolField("limitPoolSizeToVRAM", LimitToVram != 0);
Report.SetNumberField("streamingBoost", Boost);
Report.SetNumberField("maxTempMemoryAllowedMB", MaxTempMB);
Report.SetBoolField("fullyLoadUsedTextures", FullyLoadUsed != 0);
Report.SetNumberField("dropMipsMode", DropMips);
Report.SetNumberField("configIssueCount", Issues.Num());
Report.SetArrayField("configIssues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture streaming CVar audit found {} configuration issues.", Issues.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Texture streaming CVar config: PoolSize={} MB, Boost={}, FullyLoad={}, Issues={}.", PoolSizeMB, Boost, FullyLoadUsed, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
