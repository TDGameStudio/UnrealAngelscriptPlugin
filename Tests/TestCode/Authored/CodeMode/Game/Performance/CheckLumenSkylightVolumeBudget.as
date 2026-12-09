/**
 * @summary Audit Lumen Translucency Radiance Volume grid resolution, frustum depth, and skylight leaking GPU overhead.
 * @topic CodeMode, GameHost, Game, Performance, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin check-lumen-skylight-volume-budget
 * @summary Inspects Lumen translucency volume froxel dimensions and GPU pass timings against runtime translucency lighting budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Lumen translucency volume audit.");
}

auto TransStats = LumenDebug::GetTranslucencyVolumeStats(World);
int32 GridPixelSize = Console::FindCVar("r.Lumen.TranslucencyVolume.GridPixelSize").GetInt();
int32 GridSizeZ = Console::FindCVar("r.Lumen.TranslucencyVolume.GridSizeZ").GetInt();
float32 TraceDistance = Console::FindCVar("r.Lumen.TranslucencyVolume.TraceDistance").GetFloat();

int32 TotalFroxels = TransStats.GridDimX * TransStats.GridDimY * TransStats.GridDimZ;
bool bFroxelBudgetExceeded = TotalFroxels > 262144 || TransStats.TranslucencyVolumeGpuMs > 1.2;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("gridPixelSize", GridPixelSize);
Report.SetNumberField("gridSizeZ", GridSizeZ);
Report.SetNumberField("gridDimX", TransStats.GridDimX);
Report.SetNumberField("gridDimY", TransStats.GridDimY);
Report.SetNumberField("gridDimZ", TransStats.GridDimZ);
Report.SetNumberField("totalFroxels", TotalFroxels);
Report.SetNumberField("traceDistanceCm", TraceDistance);
Report.SetNumberField("volumeVramMB", TransStats.VolumeMemoryMB);
Report.SetNumberField("translucencyVolumeGpuMs", TransStats.TranslucencyVolumeGpuMs);
Report.SetBoolField("froxelBudgetExceeded", bFroxelBudgetExceeded);

UE_LOGFMT(LogAngelscript, Log, "Lumen TranslucencyVolume audit: {}x{}x{} ({} froxels), {}ms GPU.", TransStats.GridDimX, TransStats.GridDimY, TransStats.GridDimZ, TotalFroxels, TransStats.TranslucencyVolumeGpuMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
