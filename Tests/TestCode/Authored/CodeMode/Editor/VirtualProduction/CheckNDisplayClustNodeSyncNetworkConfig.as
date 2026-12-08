/**
 * @version v1
 * @summary Audits ADisplayClusterRootActor cluster nodes for duplicate host endpoints, missing primary nodes, and mismatched sync policies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-n-display-clust-node-sync-network-config
 */
/**
 * @begin check-n-display-clust-node-sync-network-config
 * @summary Inspects nDisplay cluster configurations in the active level to validate primary node designation, host/port uniqueness, and swap-sync policy.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray ClusterIssues;
int32 InspectedClusters = 0;
int32 TotalClusterNodes = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !VpAudit::IsDisplayClusterRootActor(Actor))
	{
		continue;
	}

	InspectedClusters += 1;
	FString PrimaryNodeId = VpAudit::GetClusterPrimaryNodeId(Actor);
	FString SyncPolicyType = VpAudit::GetClusterSyncPolicyType(Actor);
	int32 NodeCount = VpAudit::GetClusterNodeCount(Actor);
	TotalClusterNodes += NodeCount;

	TMap<FString, int32> EndpointCounts;
	bool bPrimaryFound = false;

	for (int32 NodeIdx = 0; NodeIdx < NodeCount; ++NodeIdx)
	{
		FString NodeId = VpAudit::GetClusterNodeId(Actor, NodeIdx);
		FString Endpoint = VpAudit::GetClusterNodeHostPort(Actor, NodeIdx);
		if (NodeId == PrimaryNodeId)
		{
			bPrimaryFound = true;
		}
		if (EndpointCounts.Contains(Endpoint))
		{
			EndpointCounts[Endpoint] = EndpointCounts[Endpoint] + 1;
		}
		else
		{
			EndpointCounts.Add(Endpoint, 1);
		}
	}

	int32 DuplicateEndpointCount = 0;
	for (auto& __Pair : EndpointCounts)
	{
		auto EndpointKey = __Pair.Key;
		auto EndpointCount = __Pair.Value;
		if (EndpointCount > 1)
		{
			DuplicateEndpointCount += 1;
		}
	}

	if (PrimaryNodeId.IsEmpty() || !bPrimaryFound || DuplicateEndpointCount > 0 || SyncPolicyType == "None")
	{
		FJsonObject Entry;
		Entry.SetStringField("clusterLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("nodeCount", NodeCount);
		Entry.SetStringField("primaryNodeId", PrimaryNodeId);
		Entry.SetBoolField("primaryNodeExists", bPrimaryFound);
		Entry.SetStringField("syncPolicyType", SyncPolicyType);
		Entry.SetNumberField("duplicateEndpointCount", DuplicateEndpointCount);
		ClusterIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedClusters", InspectedClusters);
Report.SetNumberField("totalClusterNodes", TotalClusterNodes);
Report.SetNumberField("issueCount", ClusterIssues.Num());
Report.SetArrayField("clusterIssues", ClusterIssues);

if (ClusterIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "nDisplay cluster audit flagged {} cluster configs with missing primary nodes, duplicate endpoints, or no sync policy.", ClusterIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} nDisplay clusters ({} nodes) with clean network and sync settings.", InspectedClusters, TotalClusterNodes);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
