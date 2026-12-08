/**
 * @version v1
 * @summary Inspects Derived Data Cache backend nodes across local, shared, Zen, and cloud tiers to report hit ratios, throughput, and offline caches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DerivedDataCache
 *
 * check-local-and-shared-ddc-health-and-hit-rates
 */
/**
 * @begin check-local-and-shared-ddc-health-and-hit-rates
 * @summary Queries FDerivedDataCacheInterface backend statistics to compute per-node hit rates, read/write MB, and flag degraded or disconnected shared DDC tiers.
 * @topic CodeMode
 */
TArray<FDDCBackendNodeStats> BackendStats;
DDCAudit::GetBackendStats(BackendStats);

FJsonArray NodesJson;
FJsonArray DegradedNodes;
int64 TotalHits = 0;
int64 TotalMisses = 0;
float64 TotalReadMB = 0.0;
float64 TotalWriteMB = 0.0;

for (int32 i = 0; i < BackendStats.Num(); ++i)
{
	FDDCBackendNodeStats Node = BackendStats[i];
	int64 Requests = Node.GetHits + Node.GetMisses;
	float64 HitRatePct = (Requests > 0) ? (float64(Node.GetHits) * 100.0 / float64(Requests)) : 0.0;

	TotalHits += Node.GetHits;
	TotalMisses += Node.GetMisses;
	TotalReadMB += Node.ReadMB;
	TotalWriteMB += Node.WriteMB;

	FJsonObject NodeObj;
	NodeObj.SetStringField("nodeName", Node.NodeName);
	NodeObj.SetStringField("backendType", Node.BackendType);
	NodeObj.SetBoolField("isOnline", Node.bIsOnline);
	NodeObj.SetBoolField("isWritable", Node.bIsWritable);
	NodeObj.SetNumberField("getHits", float64(Node.GetHits));
	NodeObj.SetNumberField("getMisses", float64(Node.GetMisses));
	NodeObj.SetNumberField("hitRatePct", HitRatePct);
	NodeObj.SetNumberField("readMB", Node.ReadMB);
	NodeObj.SetNumberField("writeMB", Node.WriteMB);
	NodeObj.SetNumberField("avgLatencyMs", Node.AverageLatencyMs);
	NodesJson.AddObject(NodeObj);

	if (!Node.bIsOnline || (Requests >= 100 && HitRatePct < 50.0))
	{
		DegradedNodes.AddObject(NodeObj);
	}
}

int64 OverallRequests = TotalHits + TotalMisses;
float64 OverallHitRatePct = (OverallRequests > 0) ? (float64(TotalHits) * 100.0 / float64(OverallRequests)) : 0.0;

FJsonObject Report;
Report.SetNumberField("backendNodeCount", BackendStats.Num());
Report.SetNumberField("overallHitRatePct", OverallHitRatePct);
Report.SetNumberField("totalReadMB", TotalReadMB);
Report.SetNumberField("totalWriteMB", TotalWriteMB);
Report.SetNumberField("degradedNodeCount", DegradedNodes.Num());
Report.SetArrayField("backendNodes", NodesJson);
Report.SetArrayField("degradedNodes", DegradedNodes);

if (DegradedNodes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DDC health audit detected {} offline or low-hit-rate cache nodes (overall hit rate: {}%).", DegradedNodes.Num(), OverallHitRatePct);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} DDC backends are healthy with {}% overall hit rate.", BackendStats.Num(), OverallHitRatePct);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
