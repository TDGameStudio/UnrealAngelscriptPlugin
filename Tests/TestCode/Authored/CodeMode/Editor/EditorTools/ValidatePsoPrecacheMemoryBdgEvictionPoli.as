/**
 * @version v1
 * @summary Validates PSO precache initializer pool size, precompile time caps, and pipeline cache memory footprint against platform memory budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-pso-precache-memory-budget-and-eviction-policy
 */
/**
 * @begin validate-pso-precache-memory-budget-and-eviction-policy
 * @summary Queries ShaderPipelineCache memory bytes and precache pool CVars to verify compliance with console and desktop RAM ceilings.
 * @topic CodeMode
 */
int64 FootprintBytes = ShaderPipelineCache::GetMemoryFootprintBytes();
float32 FootprintMb = float32(FootprintBytes) / (1024.0f * 1024.0f);
float32 BudgetMb = 64.0f;

int32 MaxPrecompileTime = Console::GetCVarInt("r.ShaderPipelineCache.MaxPrecompileTime");
int32 GlobalInitCount = Console::GetCVarInt("r.PSOPrecache.GlobalGraphicsPSOInitializerCount");
int32 KeepInMemory = Console::GetCVarInt("r.PSOPrecache.KeepInMemoryUntilUsed");

FJsonArray Findings;
if (FootprintMb > BudgetMb)
{
	Findings.AddString(FString::Format("PSO cache memory footprint ({} MB) exceeds {} MB budget.", FootprintMb, BudgetMb));
}
if (KeepInMemory == 1 && FootprintMb > 32.0f)
{
	Findings.AddString("r.PSOPrecache.KeepInMemoryUntilUsed=1 with >32 MB cache may pressure low-RAM platforms.");
}
if (MaxPrecompileTime <= 0 || MaxPrecompileTime > 120)
{
	Findings.AddString(FString::Format("r.ShaderPipelineCache.MaxPrecompileTime={}s is outside recommended 1-120s window.", MaxPrecompileTime));
}

FJsonObject Report;
Report.SetBoolField("passed", Findings.Num() == 0);
Report.SetNumberField("footprintMb", FootprintMb);
Report.SetNumberField("budgetMb", BudgetMb);
Report.SetNumberField("maxPrecompileTimeSec", MaxPrecompileTime);
Report.SetNumberField("globalGraphicsPsoInitCount", GlobalInitCount);
Report.SetNumberField("keepInMemoryUntilUsed", KeepInMemory);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Validated PSO cache memory budget: {} MB / {} MB ({} findings).", FootprintMb, BudgetMb, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
