/**
 * @version v1
 * @summary Audits live and INI PSO precaching and ShaderPipelineCache CVars to ensure shipping hitch-mitigation flags are consistently enabled.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-pso-precaching-c-vars-bundled-cache-mode
 */
/**
 * @begin check-pso-precaching-c-vars-bundled-cache-mode
 * @summary Inspects r.PSOPrecaching, proxy creation deferral, and r.ShaderPipelineCache startup CVars against UE5 shipping PSO guidelines.
 * @topic CodeMode
 */
int32 PsoPrecaching = Console::GetCVarInt("r.PSOPrecaching");
int32 ProxyCreationMode = Console::GetCVarInt("r.PSOPrecache.ProxyCreationWhenPSOReady");
int32 CacheEnabled = Console::GetCVarInt("r.ShaderPipelineCache.Enabled");
int32 StartupMode = Console::GetCVarInt("r.ShaderPipelineCache.StartupMode");
float32 BatchTimeMs = Console::GetCVarFloat("r.ShaderPipelineCache.BatchTime");
int32 LogPso = Console::GetCVarInt("r.ShaderPipelineCache.LogPSO");

FJsonArray Findings;
if (PsoPrecaching != 1)
{
	Findings.AddString(FString::Format("r.PSOPrecaching={}; UE5 runtime PSO precaching should be enabled (1) for DX12/Vulkan.", PsoPrecaching));
}
if (CacheEnabled != 1)
{
	Findings.AddString("r.ShaderPipelineCache.Enabled is 0; bundled PSO cache playback is disabled.");
}
if (StartupMode == 0)
{
	Findings.AddString("r.ShaderPipelineCache.StartupMode=0 (Paused); precompilation will not start until resumed explicitly.");
}
if (BatchTimeMs > 25.0f)
{
	Findings.AddString(FString::Format("r.ShaderPipelineCache.BatchTime={}ms may cause frame hitches during background PSO compilation.", BatchTimeMs));
}
if (LogPso != 0)
{
	Findings.AddString("r.ShaderPipelineCache.LogPSO is enabled; disable in shipping to avoid runtime disk I/O.");
}

FJsonObject Report;
Report.SetBoolField("passed", Findings.Num() == 0);
Report.SetNumberField("psoPrecaching", PsoPrecaching);
Report.SetNumberField("proxyCreationWhenPsoReady", ProxyCreationMode);
Report.SetNumberField("shaderPipelineCacheEnabled", CacheEnabled);
Report.SetNumberField("startupMode", StartupMode);
Report.SetNumberField("batchTimeMs", BatchTimeMs);
Report.SetNumberField("logPso", LogPso);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited PSO precaching and bundled cache CVars: {} findings.", Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
