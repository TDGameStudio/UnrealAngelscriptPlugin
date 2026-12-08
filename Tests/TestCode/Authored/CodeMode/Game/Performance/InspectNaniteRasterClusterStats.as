/**
 * @version v1
 * @summary Audit runtime Nanite hardware and software rasterization bin counts, visible clusters, and programmable rasterizer overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-nanite-raster-cluster-stats
 */
/**
 * @begin inspect-nanite-raster-cluster-stats
 * @summary Queries Nanite rasterizer stats from NaniteDebug to quantify HW vs SW cluster split and programmable WPO or masked bin pressure.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite rasterization telemetry audit.");
}

auto RasterStats = NaniteDebug::GetRasterStats(World);
int32 TotalClusters = RasterStats.HardwareRasterClusters + RasterStats.SoftwareRasterClusters;
float64 SwClusterPct = TotalClusters > 0 ? (float64(RasterStats.SoftwareRasterClusters) / float64(TotalClusters)) * 100.0 : 0.0;
float64 ProgrammableBinPct = RasterStats.TotalRasterBins > 0
	? (float64(RasterStats.ProgrammableRasterBins) / float64(RasterStats.TotalRasterBins)) * 100.0
	: 0.0;

bool bHighProgrammableCost = ProgrammableBinPct > 35.0 || RasterStats.ProgrammableRasterBins > 24;
bool bClusterBudgetExceeded = TotalClusters > RasterStats.MaxVisibleClusterBudget;

FJsonArray TopBins;
for (int32 Idx = 0; Idx < RasterStats.TopMaterialBins.Num() && Idx < 20; ++Idx)
{
	auto Bin = RasterStats.TopMaterialBins[Idx];
	FJsonObject BinObj;
	BinObj.SetStringField("materialName", Bin.MaterialName);
	BinObj.SetBoolField("usesWorldPositionOffset", Bin.bUsesWPO);
	BinObj.SetBoolField("isMasked", Bin.bIsMasked);
	BinObj.SetNumberField("clusterCount", Bin.ClusterCount);
	BinObj.SetNumberField("gpuTimeMs", Bin.GpuTimeMs);
	TopBins.AddObject(BinObj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("hardwareRasterClusters", RasterStats.HardwareRasterClusters);
Report.SetNumberField("softwareRasterClusters", RasterStats.SoftwareRasterClusters);
Report.SetNumberField("totalVisibleClusters", TotalClusters);
Report.SetNumberField("maxVisibleClusterBudget", RasterStats.MaxVisibleClusterBudget);
Report.SetNumberField("softwareClusterPct", SwClusterPct);
Report.SetNumberField("totalRasterBins", RasterStats.TotalRasterBins);
Report.SetNumberField("programmableRasterBins", RasterStats.ProgrammableRasterBins);
Report.SetNumberField("programmableBinPct", ProgrammableBinPct);
Report.SetBoolField("highProgrammableRasterCost", bHighProgrammableCost);
Report.SetBoolField("clusterBudgetExceeded", bClusterBudgetExceeded);
Report.SetArrayField("topMaterialBins", TopBins);

if (bHighProgrammableCost || bClusterBudgetExceeded)
{
	UE_LOGFMT(LogAngelscript, Warning, "Nanite raster pressure: {} clusters ({}% SW), {}/{} programmable bins.", TotalClusters, SwClusterPct, RasterStats.ProgrammableRasterBins, RasterStats.TotalRasterBins);
}
UE_LOGFMT(LogAngelscript, Log, "Nanite raster telemetry: {} visible clusters, {} bins ({}% programmable).", TotalClusters, RasterStats.TotalRasterBins, ProgrammableBinPct);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
