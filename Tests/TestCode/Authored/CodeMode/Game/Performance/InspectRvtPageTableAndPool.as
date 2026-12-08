/**
 * @version v1
 * @summary Audit Runtime Virtual Texture physical pool residency, feedback buffer overflow, and virtual tile upload throughput.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-rvt-page-table-and-pool
 */
/**
 * @begin inspect-rvt-page-table-and-pool
 * @summary Queries RVT physical pool allocation and feedback overflow counters to diagnose blurry landscape or decal virtual textures.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Runtime Virtual Texture pool audit.");
}

auto RvtStats = StreamingDebug::GetRuntimeVirtualTextureStats(World);
FJsonArray PoolArray;
int32 SaturatedPoolCount = 0;

for (int32 Idx = 0; Idx < RvtStats.PhysicalPools.Num(); ++Idx)
{
	auto Pool = RvtStats.PhysicalPools[Idx];
	float64 ResidencyPct = Pool.TotalPages > 0
		? (float64(Pool.AllocatedPages) / float64(Pool.TotalPages)) * 100.0
		: 0.0;

	if (ResidencyPct > 90.0 || Pool.EvictedPagesThisFrame > 16)
	{
		SaturatedPoolCount += 1;
	}

	FJsonObject Obj;
	Obj.SetStringField("poolFormat", Pool.FormatName);
	Obj.SetNumberField("tileSize", Pool.TileSize);
	Obj.SetNumberField("allocatedPages", Pool.AllocatedPages);
	Obj.SetNumberField("totalPages", Pool.TotalPages);
	Obj.SetNumberField("residencyPct", ResidencyPct);
	Obj.SetNumberField("evictedPagesThisFrame", Pool.EvictedPagesThisFrame);
	Obj.SetNumberField("poolMemoryMB", Pool.PoolMemoryMB);
	PoolArray.AddObject(Obj);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("physicalPoolCount", RvtStats.PhysicalPools.Num());
Report.SetNumberField("saturatedPoolCount", SaturatedPoolCount);
Report.SetNumberField("totalRvtVramMB", RvtStats.TotalVramMB);
Report.SetNumberField("tilesUploadedThisFrame", RvtStats.TilesUploadedThisFrame);
Report.SetNumberField("feedbackOverflowCount", RvtStats.FeedbackOverflowCount);
Report.SetBoolField("feedbackOverflowDetected", RvtStats.FeedbackOverflowCount > 0);
Report.SetArrayField("physicalPools", PoolArray);

UE_LOGFMT(LogAngelscript, Log, "RVT pool audit: {} pools ({} MB), {} saturated, {} tiles uploaded.", RvtStats.PhysicalPools.Num(), RvtStats.TotalVramMB, SaturatedPoolCount, RvtStats.TilesUploadedThisFrame);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
