/**
 * @version v1
 * @summary Audit GUObjectClusters health, cluster object density, and cluster dissolution rates to diagnose GC reachability slowdown.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-gc-cluster-fragmentation
 */
/**
 * @begin check-gc-cluster-fragmentation
 * @summary Queries GUObjectClusters stats for active clusters, clustered object count, referenced clusters, and dissolved cluster count.
 * @topic CodeMode
 */
FGCClusterStats ClusterStats = GCDebug::GetClusterStats();

int32 ActiveClusters = ClusterStats.NumActiveClusters;
int32 ClusteredObjects = ClusterStats.NumClusteredObjects;
int32 DissolvedClusters = ClusterStats.NumDissolvedClusters;
int32 FreeClusterSlots = ClusterStats.NumFreeClusterSlots;
float AvgObjectsPerCluster = ActiveClusters > 0 ? float(ClusteredObjects) / float(ActiveClusters) : 0.0f;
float DissolutionRatio = (ActiveClusters + DissolvedClusters) > 0
	? (float(DissolvedClusters) / float(ActiveClusters + DissolvedClusters)) * 100.0f
	: 0.0f;

FJsonObject Report;
Report.SetNumberField("activeClusters", ActiveClusters);
Report.SetNumberField("clusteredObjects", ClusteredObjects);
Report.SetNumberField("dissolvedClusters", DissolvedClusters);
Report.SetNumberField("freeClusterSlots", FreeClusterSlots);
Report.SetNumberField("avgObjectsPerCluster", AvgObjectsPerCluster);
Report.SetNumberField("dissolutionPercent", DissolutionRatio);
Report.SetBoolField("fragmentationWarning", DissolutionRatio > 25.0f || AvgObjectsPerCluster < 4.0f);

if (DissolutionRatio > 25.0f)
{
	UE_LOGFMT(LogAngelscript, Warning, "GC cluster dissolution high ({}%): {} dissolved vs {} active clusters.", DissolutionRatio, DissolvedClusters, ActiveClusters);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GC cluster audit: {} active clusters ({} objects, avg {}/cluster, {}% dissolved).", ActiveClusters, ClusteredObjects, AvgObjectsPerCluster, DissolutionRatio);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
