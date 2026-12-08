/**
 * @version v1
 * @summary Detect Hardware Ray Tracing TLAS instance bloat and dynamic BLAS rebuild overhead from skinned and instanced meshes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-lumen-tlas-instance-bloat
 */
/**
 * @begin check-lumen-tlas-instance-bloat
 * @summary Queries RHI ray-tracing scene telemetry to flag excessive TLAS instances, per-frame dynamic BLAS rebuilds, and ISM culling gaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for HWRT TLAS instance audit.");
}

auto RtStats = RHIDebug::GetRayTracingSceneStats(World);
float32 IsmCullRadius = Console::FindCVar("r.RayTracing.Geometry.InstancedStaticMeshes.CullClusterMaxRadius").GetFloat();
int32 MaxTlasBudget = 100000;

float64 TlasBudgetPct = (float64(RtStats.TotalTlasInstances) / float64(MaxTlasBudget)) * 100.0;
bool bDynamicRebuildHeavy = RtStats.DynamicBlasRebuildsPerFrame > 120 || RtStats.DynamicGeometryUpdateGpuMs > 1.5;

FJsonArray TopCategories;
for (int32 Idx = 0; Idx < RtStats.CategoryBreakdown.Num() && Idx < 15; ++Idx)
{
	auto Cat = RtStats.CategoryBreakdown[Idx];
	FJsonObject Obj;
	Obj.SetStringField("category", Cat.CategoryName);
	Obj.SetNumberField("instanceCount", Cat.InstanceCount);
	Obj.SetNumberField("triangleCount", Cat.TriangleCount);
	Obj.SetNumberField("blasMemoryMB", Cat.BlasMemoryMB);
	TopCategories.AddObject(Obj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalTlasInstances", RtStats.TotalTlasInstances);
Report.SetNumberField("tlasBudgetUtilizationPct", TlasBudgetPct);
Report.SetNumberField("dynamicBlasRebuildsPerFrame", RtStats.DynamicBlasRebuildsPerFrame);
Report.SetNumberField("dynamicGeometryUpdateGpuMs", RtStats.DynamicGeometryUpdateGpuMs);
Report.SetNumberField("totalBlasVramMB", RtStats.TotalBlasMemoryMB);
Report.SetNumberField("ismCullClusterMaxRadius", IsmCullRadius);
Report.SetBoolField("dynamicRebuildBudgetExceeded", bDynamicRebuildHeavy);
Report.SetArrayField("categoryBreakdown", TopCategories);

UE_LOGFMT(LogAngelscript, Log, "HWRT TLAS audit: {} instances ({} MB BLAS), {} dynamic rebuilds/frame.", RtStats.TotalTlasInstances, RtStats.TotalBlasMemoryMB, RtStats.DynamicBlasRebuildsPerFrame);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
