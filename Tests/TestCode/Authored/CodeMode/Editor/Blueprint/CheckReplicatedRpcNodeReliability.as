/**
 * @version v1
 * @summary Audits Blueprint Reliable RPC calls invoked from ReceiveTick, Timelines, or continuous input events.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-replicated-rpc-node-reliability
 */
/**
 * @begin check-replicated-rpc-node-reliability
 * @summary Detects Reliable Server, Client, and Multicast RPC K2Nodes triggered on high-frequency Tick or Timeline paths that risk reliable buffer overflow.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray ReliableRpcRisks;
int32 AuditedBlueprints = 0;
int32 TotalReliableRpcCalls = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (!Node.bIsRpcCall || !Node.bIsReliableRpc)
		{
			continue;
		}

		TotalReliableRpcCalls += 1;
		bool bFromTick = BlueprintAudit::IsReachableFromEvent(PackagePath, Node.NodeGuid, "ReceiveTick");
		bool bFromTimeline = BlueprintAudit::IsReachableFromTimelineUpdate(PackagePath, Node.NodeGuid);

		if (!bFromTick && !bFromTimeline)
		{
			continue;
		}

		FJsonObject Risk;
		Risk.SetStringField("package", PackagePath);
		Risk.SetStringField("graph", Node.GraphName);
		Risk.SetStringField("rpcName", Node.TargetMemberName);
		Risk.SetStringField("rpcScope", Node.RpcNetScope);
		Risk.SetBoolField("reachableFromTick", bFromTick);
		Risk.SetBoolField("reachableFromTimelineUpdate", bFromTimeline);
		ReliableRpcRisks.AddObject(Risk);
		UE_LOGFMT(LogAngelscript, Warning, "Reliable RPC {} ({}) invoked on high-frequency path in {}.", Node.TargetMemberName, Node.RpcNetScope, PackagePath);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalReliableRpcCalls", TotalReliableRpcCalls);
Report.SetNumberField("highFrequencyReliableRisks", ReliableRpcRisks.Num());
Report.SetArrayField("risks", ReliableRpcRisks);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Reliable RPC calls across {} Blueprints; flagged {} Tick/Timeline saturation risks.", TotalReliableRpcCalls, AuditedBlueprints, ReliableRpcRisks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
