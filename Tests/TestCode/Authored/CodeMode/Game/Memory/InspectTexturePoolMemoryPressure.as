/**
 * @version v1
 * @summary Audit texture streaming pool allocation, required pool headroom, and over-budget mip pressure during runtime gameplay.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-texture-pool-memory-pressure
 */
/**
 * @begin inspect-texture-pool-memory-pressure
 * @summary Queries MemoryDebug::GetTextureStreamingStats() for pool size, allocated bytes, required pool, and non-streaming texture overhead.
 * @topic CodeMode
 */
FTextureStreamingPoolStats StreamStats = MemoryDebug::GetTextureStreamingStats();
float BytesPerMB = 1024.0f * 1024.0f;

float PoolSizeMB = float(StreamStats.PoolSizeBytes) / BytesPerMB;
float AllocatedMB = float(StreamStats.AllocatedBytes) / BytesPerMB;
float RequiredMB = float(StreamStats.RequiredPoolBytes) / BytesPerMB;
float NonStreamingMB = float(StreamStats.NonStreamingBytes) / BytesPerMB;
float OverBudgetMB = RequiredMB > PoolSizeMB ? (RequiredMB - PoolSizeMB) : 0.0f;
float UtilizationPct = PoolSizeMB > 0.0f ? (AllocatedMB / PoolSizeMB) * 100.0f : 0.0f;

FJsonObject Report;
Report.SetNumberField("poolSizeMB", PoolSizeMB);
Report.SetNumberField("allocatedMB", AllocatedMB);
Report.SetNumberField("requiredPoolMB", RequiredMB);
Report.SetNumberField("nonStreamingMB", NonStreamingMB);
Report.SetNumberField("overBudgetMB", OverBudgetMB);
Report.SetNumberField("utilizationPercent", UtilizationPct);
Report.SetNumberField("numStreamingTextures", StreamStats.NumStreamingTextures);
Report.SetBoolField("isOverBudget", OverBudgetMB > 0.0f);

if (OverBudgetMB > 0.0f)
{
	UE_LOGFMT(LogAngelscript, Warning, "Texture streaming pool over budget by {} MB (required {} MB vs pool {} MB).", OverBudgetMB, RequiredMB, PoolSizeMB);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Texture streaming pool healthy: {}/{} MB allocated ({}%), {} MB non-streaming.", AllocatedMB, PoolSizeMB, UtilizationPct, NonStreamingMB);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
