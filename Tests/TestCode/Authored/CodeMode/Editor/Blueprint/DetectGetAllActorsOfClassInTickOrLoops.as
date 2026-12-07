/**
 * @version v1
 * @summary Detects GetAllActorsOfClass and GetAllActorsWithInterface calls reachable from ReceiveTick or loop bodies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-get-all-actors-of-class-in-tick-or-loops
 */
/**
 * @begin detect-get-all-actors-of-class-in-tick-or-loops
 * @summary Traces execution paths from Event Tick and loop macros to expensive world actor iteration K2Nodes.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(n"/Game", BlueprintAssets, true);

FJsonArray CriticalFindings;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = f"{Asset.PackageName}";
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_CallFunction")
		{
			continue;
		}

		bool bIsWorldScan = Node.TargetMemberName == "GetAllActorsOfClass"
			|| Node.TargetMemberName == "GetAllActorsWithInterface"
			|| Node.TargetMemberName == "GetAllActorsWithTag";
		if (!bIsWorldScan)
		{
			continue;
		}

		bool bInTick = BlueprintAudit::IsReachableFromEvent(PackagePath, Node.NodeGuid, "ReceiveTick");
		bool bInLoop = BlueprintAudit::IsInsideLoopBody(PackagePath, Node.NodeGuid);
		if (!bInTick && !bInLoop)
		{
			continue;
		}

		FJsonObject Finding;
		Finding.SetStringField("package", PackagePath);
		Finding.SetStringField("graph", Node.GraphName);
		Finding.SetStringField("function", Node.TargetMemberName);
		Finding.SetBoolField("reachableFromTick", bInTick);
		Finding.SetBoolField("insideLoopBody", bInLoop);
		CriticalFindings.AddObject(Finding);
		Warning(f"Expensive actor scan {Node.TargetMemberName} in hot path of {PackagePath} ({Node.GraphName}).");
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("hotPathScanViolations", CriticalFindings.Num());
Report.SetArrayField("violations", CriticalFindings);

Log(f"Audited {AuditedBlueprints} Blueprints and detected {CriticalFindings.Num()} world-scan calls inside Tick or loop bodies.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
