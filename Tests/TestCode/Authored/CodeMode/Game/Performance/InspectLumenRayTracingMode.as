/**
 * @version v1
 * @summary Audit active Lumen GI and Reflections ray-tracing mode (HWRT vs SWRT), Mesh SDF budgets, and scene BVH counts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-lumen-ray-tracing-mode
 */
/**
 * @begin inspect-lumen-ray-tracing-mode
 * @summary Inspects Lumen HWRT vs SWRT console variables and LumenDebug scene telemetry to verify ray-tracing path and trace budget compliance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Lumen HWRT vs SWRT audit.");
}

bool bHwrtEnabled = Console::FindCVar("r.Lumen.HardwareRayTracing").GetInt() != 0;
bool bHitLighting = Console::FindCVar("r.Lumen.HardwareRayTracing.LightingMode").GetInt() >= 2;
bool bTraceMeshSdfs = Console::FindCVar("r.Lumen.TraceMeshSDFs").GetInt() != 0;
float32 MaxTraceDist = Console::FindCVar("r.LumenScene.SurfaceCache.MaxTraceDistance").GetFloat();

auto SceneStats = LumenDebug::GetSceneStats(World);
FString ActivePath = bHwrtEnabled ? (bHitLighting ? "HWRT_HitLighting" : "HWRT_SurfaceCache") : (bTraceMeshSdfs ? "SWRT_DetailTracing" : "SWRT_GlobalSDFOnly");
bool bSdfBudgetExceeded = !bHwrtEnabled && SceneStats.ActiveMeshSdfCount > 2048;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("activeTracingPath", ActivePath);
Report.SetBoolField("hardwareRayTracingEnabled", bHwrtEnabled);
Report.SetBoolField("hitLightingEnabled", bHitLighting);
Report.SetBoolField("traceMeshSdfsEnabled", bTraceMeshSdfs);
Report.SetNumberField("maxTraceDistanceCm", MaxTraceDist);
Report.SetNumberField("lumenPrimitiveCount", SceneStats.LumenPrimitiveCount);
Report.SetNumberField("activeMeshSdfCount", SceneStats.ActiveMeshSdfCount);
Report.SetNumberField("hwrtBvhInstanceCount", SceneStats.HwrtBvhInstanceCount);
Report.SetNumberField("lumenSceneGpuMs", SceneStats.LumenSceneUpdateGpuMs);
Report.SetBoolField("sdfBudgetExceeded", bSdfBudgetExceeded);

UE_LOGFMT(LogAngelscript, Log, "Lumen tracing audit: path={}, primitives={}, meshSDFs={}, GPU={}ms.", ActivePath, SceneStats.LumenPrimitiveCount, SceneStats.ActiveMeshSdfCount, SceneStats.LumenSceneUpdateGpuMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
