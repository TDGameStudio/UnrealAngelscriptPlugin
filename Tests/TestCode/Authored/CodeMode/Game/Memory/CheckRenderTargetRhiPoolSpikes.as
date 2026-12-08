/**
 * @version v1
 * @summary Audit RHI GPU resource pools for RenderTargets, VertexBuffers, IndexBuffers, and StructuredBuffers to catch VRAM allocation spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-render-target-rhi-pool-spikes
 */
/**
 * @begin check-render-target-rhi-pool-spikes
 * @summary Queries MemoryDebug::GetRHIAllocatorStats() to inspect GPU resource pool counts and megabyte usage against VRAM budgets.
 * @topic CodeMode
 */
FRHIAllocatorStats RHIStats = MemoryDebug::GetRHIAllocatorStats();
float BytesPerMB = 1024.0f * 1024.0f;

float RenderTargetsMB = float(RHIStats.RenderTargetPoolBytes) / BytesPerMB;
float VertexBuffersMB = float(RHIStats.VertexBufferBytes) / BytesPerMB;
float IndexBuffersMB = float(RHIStats.IndexBufferBytes) / BytesPerMB;
float StructuredBuffersMB = float(RHIStats.StructuredBufferBytes) / BytesPerMB;
float TotalRHIMB = RenderTargetsMB + VertexBuffersMB + IndexBuffersMB + StructuredBuffersMB;

float RenderTargetBudgetMB = 512.0f;
bool bRTAlert = RenderTargetsMB > RenderTargetBudgetMB;

FJsonObject Report;
Report.SetNumberField("renderTargetPoolMB", RenderTargetsMB);
Report.SetNumberField("renderTargetCount", RHIStats.RenderTargetCount);
Report.SetNumberField("vertexBuffersMB", VertexBuffersMB);
Report.SetNumberField("indexBuffersMB", IndexBuffersMB);
Report.SetNumberField("structuredBuffersMB", StructuredBuffersMB);
Report.SetNumberField("totalTrackedRHIMB", TotalRHIMB);
Report.SetNumberField("renderTargetBudgetMB", RenderTargetBudgetMB);
Report.SetBoolField("renderTargetOverBudget", bRTAlert);

if (bRTAlert)
{
	UE_LOGFMT(LogAngelscript, Warning, "RHI RenderTarget pool spike: {} MB across {} targets (budget {} MB).", RenderTargetsMB, RHIStats.RenderTargetCount, RenderTargetBudgetMB);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "RHI GPU pool audit: {} MB total ({} MB RTs, {} MB VBs, {} MB SBs).", TotalRHIMB, RenderTargetsMB, VertexBuffersMB, StructuredBuffersMB);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
