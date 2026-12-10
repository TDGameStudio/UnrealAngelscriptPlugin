/**
 * @summary Profile Nanite two-pass HZB culling efficiency, BVH hierarchy node visits, and occluded instance ratios per runtime view.
 * @topic CodeMode, GameTest, Game, Performance, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin profile-nanite-culling-hierarchy-node-visits
 * @summary Collects Nanite main-pass and post-pass HZB culling telemetry to evaluate instance occlusion rates and hierarchy traversal depth.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Nanite culling hierarchy profiling.");
}

auto CullStats = NaniteDebug::GetCullingStats(World);
float64 MainPassCullRatePct = CullStats.CandidateInstances > 0
	? (float64(CullStats.MainPassCulledInstances) / float64(CullStats.CandidateInstances)) * 100.0
	: 0.0;
float64 PostPassRevisitPct = CullStats.CandidateInstances > 0
	? (float64(CullStats.PostPassCandidateInstances) / float64(CullStats.CandidateInstances)) * 100.0
	: 0.0;
float64 NodesPerVisibleCluster = CullStats.VisibleClusters > 0
	? float64(CullStats.HierarchyNodesVisited) / float64(CullStats.VisibleClusters)
	: 0.0;

bool bInefficientTraversal = NodesPerVisibleCluster > 8.0 || PostPassRevisitPct > 40.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("candidateInstances", CullStats.CandidateInstances);
Report.SetNumberField("mainPassCulledInstances", CullStats.MainPassCulledInstances);
Report.SetNumberField("postPassCandidateInstances", CullStats.PostPassCandidateInstances);
Report.SetNumberField("mainPassCullRatePct", MainPassCullRatePct);
Report.SetNumberField("postPassRevisitPct", PostPassRevisitPct);
Report.SetNumberField("hierarchyNodesVisited", CullStats.HierarchyNodesVisited);
Report.SetNumberField("visibleClusters", CullStats.VisibleClusters);
Report.SetNumberField("nodesPerVisibleCluster", NodesPerVisibleCluster);
Report.SetBoolField("inefficientTraversalFlag", bInefficientTraversal);

UE_LOGFMT(LogAngelscript, Log, "Nanite culling profile: {} candidates, mainCull={}%, nodes/cluster={}.", CullStats.CandidateInstances, MainPassCullRatePct, NodesPerVisibleCluster);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
