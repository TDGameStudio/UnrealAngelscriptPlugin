/**
 * @version v1
 * @summary Inspects RecastNavMesh tile counts, polygon budgets, dirty rebuild queues, and navmesh memory footprint via Clang C++ internals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-recast-navmesh-tile-and-poly-stats
 */
/**
 * @begin inspect-recast-navmesh-tile-and-poly-stats
 * @summary Queries RecastNavMesh internal tile, polygon, off-mesh connection, and dirty rebuild statistics for runtime memory auditing.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for RecastNavMesh tile inspection.");
}

TArray<ARecastNavMesh> NavMeshes;
GetAllActorsOfClass(NavMeshes);

FJsonArray MeshReports;
int32 TotalTiles = 0;
int32 TotalDirtyTiles = 0;
int64 TotalMemoryBytes = 0;

for (int32 Index = 0; Index < NavMeshes.Num(); ++Index)
{
	ARecastNavMesh RecastMesh = NavMeshes[Index];
	if (RecastMesh == nullptr)
	{
		continue;
	}

	FRecastNavMeshStats Stats = NavDebug::GetNavMeshTileStats(RecastMesh);
	TotalTiles += Stats.ActiveTileCount;
	TotalDirtyTiles += Stats.DirtyTileCount;
	TotalMemoryBytes += Stats.AllocatedMemoryBytes;

	FJsonObject Entry;
	Entry.SetStringField("navMesh", RecastMesh.GetActorNameOrLabel());
	Entry.SetNumberField("activeTiles", Stats.ActiveTileCount);
	Entry.SetNumberField("maxTiles", Stats.MaxTileCount);
	Entry.SetNumberField("totalPolys", Stats.TotalPolyCount);
	Entry.SetNumberField("offMeshConnections", Stats.OffMeshConnectionCount);
	Entry.SetNumberField("dirtyTiles", Stats.DirtyTileCount);
	Entry.SetNumberField("memoryKB", float64(Stats.AllocatedMemoryBytes) / 1024.0);
	MeshReports.AddObject(Entry);

	if (Stats.DirtyTileCount > 16)
	{
		UE_LOGFMT(LogAngelscript, Warning, "RecastNavMesh {} has {} dirty tiles queued for rebuild.", RecastMesh.GetActorNameOrLabel(), Stats.DirtyTileCount);
	}
}

FJsonObject Report;
Report.SetNumberField("recastNavMeshCount", NavMeshes.Num());
Report.SetNumberField("totalActiveTiles", TotalTiles);
Report.SetNumberField("totalDirtyTiles", TotalDirtyTiles);
Report.SetNumberField("totalMemoryMB", float64(TotalMemoryBytes) / (1024.0 * 1024.0));
Report.SetArrayField("navMeshes", MeshReports);

UE_LOGFMT(LogAngelscript, Log, "RecastNavMesh audit: {} navmeshes, {} active tiles, {} dirty tiles.", NavMeshes.Num(), TotalTiles, TotalDirtyTiles);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
