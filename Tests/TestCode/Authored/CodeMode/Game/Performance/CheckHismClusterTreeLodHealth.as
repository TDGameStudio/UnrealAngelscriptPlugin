/**
 * @version v1
 * @summary Audit HISM internal ClusterTree depth, leaf density, and LOD transition health via engine-internal instancing telemetry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-hism-cluster-tree-lod-health
 */
/**
 * @begin check-hism-cluster-tree-lod-health
 * @summary Inspects UHierarchicalInstancedStaticMeshComponent ClusterTree nodes, async rebuild counts, and per-instance custom data bloat.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for HISM ClusterTree health audit.");
}

auto TreeStats = InstancingDebug::GetHismClusterTreeStats(World);
int32 DeepTreeCount = 0;
int32 PendingRebuildCount = 0;
int32 HighCustomDataCount = 0;
FJsonArray FlaggedHisms;

for (int32 Idx = 0; Idx < TreeStats.Num(); ++Idx)
{
	auto Entry = TreeStats[Idx];
	bool bDeepTree = Entry.TreeDepth > 6 || Entry.ClusterNodeCount > 4096;
	bool bRebuilding = Entry.bAsyncTreeBuildInProgress || Entry.TreeRebuildsLastSecond > 0;
	bool bHeavyCustomData = Entry.CustomDataFloatsPerInstance >= 16 && Entry.InstanceCount > 1000;

	if (bDeepTree)
	{
		DeepTreeCount += 1;
	}
	if (bRebuilding)
	{
		PendingRebuildCount += 1;
	}
	if (bHeavyCustomData)
	{
		HighCustomDataCount += 1;
	}

	if ((bDeepTree || bRebuilding || bHeavyCustomData) && FlaggedHisms.Num() < 25)
	{
		FJsonObject Item;
		Item.SetStringField("actorName", Entry.ActorName);
		Item.SetStringField("componentName", Entry.ComponentName);
		Item.SetNumberField("instanceCount", Entry.InstanceCount);
		Item.SetNumberField("clusterNodeCount", Entry.ClusterNodeCount);
		Item.SetNumberField("treeDepth", Entry.TreeDepth);
		Item.SetNumberField("customDataFloatsPerInstance", Entry.CustomDataFloatsPerInstance);
		Item.SetNumberField("treeRebuildsLastSecond", Entry.TreeRebuildsLastSecond);
		FlaggedHisms.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("evaluatedHismComponents", TreeStats.Num());
Report.SetNumberField("deepOrLargeClusterTrees", DeepTreeCount);
Report.SetNumberField("activeOrRecentTreeRebuilds", PendingRebuildCount);
Report.SetNumberField("highCustomDataBandwidthCount", HighCustomDataCount);
Report.SetArrayField("flaggedHismComponents", FlaggedHisms);

UE_LOGFMT(LogAngelscript, Log, "HISM ClusterTree audit: {} HISMs evaluated, {} deep trees, {} rebuilding, {} heavy custom data.", TreeStats.Num(), DeepTreeCount, PendingRebuildCount, HighCustomDataCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
