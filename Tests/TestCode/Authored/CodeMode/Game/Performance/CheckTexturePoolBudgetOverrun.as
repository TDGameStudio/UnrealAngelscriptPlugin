/**
 * @version v1
 * @summary Diagnose texture streaming pool over-budget pressure via IStreamingManager to report pool size, required memory, and dropped mips.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-texture-pool-budget-overrun
 */
/**
 * @begin check-texture-pool-budget-overrun
 * @summary Queries IStreamingManager::GetTextureStreamingStats and flags over-budget VRAM utilization and mip-drop counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for texture streaming pool overrun audit.");
}

auto Stats = StreamingDebug::GetTextureStreamingStats();
float64 UtilizationPct = Stats.PoolSizeMB > 0.01 ? (Stats.AllocatedMemoryMB / Stats.PoolSizeMB) * 100.0 : 0.0;
float64 OverBudgetMB = Stats.RequiredPoolMB - Stats.PoolSizeMB;
if (OverBudgetMB < 0.0)
{
	OverBudgetMB = 0.0;
}

bool bIsOverBudget = OverBudgetMB > 0.0 || Stats.NumTexturesWithDroppedMips > 0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("poolSizeMB", Stats.PoolSizeMB);
Report.SetNumberField("allocatedMemoryMB", Stats.AllocatedMemoryMB);
Report.SetNumberField("requiredPoolMB", Stats.RequiredPoolMB);
Report.SetNumberField("overBudgetMB", OverBudgetMB);
Report.SetNumberField("poolUtilizationPct", UtilizationPct);
Report.SetNumberField("numStreamedTextures", Stats.NumStreamedTextures);
Report.SetNumberField("numTexturesWithDroppedMips", Stats.NumTexturesWithDroppedMips);
Report.SetBoolField("isOverBudget", bIsOverBudget);

if (bIsOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture streaming pool over budget by {} MB ({} textures with dropped mips).", OverBudgetMB, Stats.NumTexturesWithDroppedMips);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Texture streaming pool healthy: {}/{} MB ({}%).", Stats.AllocatedMemoryMB, Stats.PoolSizeMB, UtilizationPct);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
