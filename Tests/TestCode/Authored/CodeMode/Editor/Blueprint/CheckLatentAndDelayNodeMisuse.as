/**
 * @version v1
 * @summary Audits Delay, RetriggerableDelay, and MoveComponentTo latent nodes wired inside Tick or loop bodies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-latent-and-delay-node-misuse
 */
/**
 * @begin check-latent-and-delay-node-misuse
 * @summary Detects latent K2Nodes placed inside ReceiveTick chains or loop bodies where latent action re-entry causes subtle bugs.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray LatentViolations;
int32 AuditedBlueprints = 0;
int32 TotalLatentNodes = 0;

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
		if (!Node.bIsLatentAction)
		{
			continue;
		}

		TotalLatentNodes += 1;
		bool bFromTick = BlueprintAudit::IsReachableFromEvent(PackagePath, Node.NodeGuid, "ReceiveTick");
		bool bInsideLoop = BlueprintAudit::IsInsideLoopBody(PackagePath, Node.NodeGuid);
		bool bGuardedByDoOnce = BlueprintAudit::IsPrecededByFlowControl(PackagePath, Node.NodeGuid, "DoOnce");

		if ((bFromTick && !bGuardedByDoOnce) || bInsideLoop)
		{
			FJsonObject Violation;
			Violation.SetStringField("package", PackagePath);
			Violation.SetStringField("graph", Node.GraphName);
			Violation.SetStringField("latentFunction", Node.TargetMemberName);
			Violation.SetBoolField("reachableFromTick", bFromTick);
			Violation.SetBoolField("insideLoopBody", bInsideLoop);
			Violation.SetBoolField("guardedByDoOnce", bGuardedByDoOnce);
			LatentViolations.AddObject(Violation);
			UE_LOGFMT(LogAngelscript, Warning, "Unsafe latent node {} in {} ({}).", Node.TargetMemberName, PackagePath, Node.GraphName);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalLatentNodes", TotalLatentNodes);
Report.SetNumberField("unsafeLatentCount", LatentViolations.Num());
Report.SetArrayField("violations", LatentViolations);

UE_LOGFMT(LogAngelscript, Log, "Audited {} latent nodes across {} Blueprints; flagged {} unsafe Tick/loop usages.", TotalLatentNodes, AuditedBlueprints, LatentViolations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
