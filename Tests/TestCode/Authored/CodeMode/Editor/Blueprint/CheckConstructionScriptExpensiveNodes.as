/**
 * @version v1
 * @summary Audits UserConstructionScript graphs for expensive or unsafe nodes that stall level editing and map load times.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-construction-script-expensive-nodes
 */
/**
 * @begin check-construction-script-expensive-nodes
 * @summary Scans UserConstructionScript K2Nodes for world traces, GetAllActorsOfClass, SpawnActor, and dynamic material creation inside loops.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

TArray<FString> ExpensiveConstructionCalls;
ExpensiveConstructionCalls.Add("GetAllActorsOfClass");
ExpensiveConstructionCalls.Add("LineTraceSingle");
ExpensiveConstructionCalls.Add("SphereTraceSingle");
ExpensiveConstructionCalls.Add("SpawnActorFromClass");
ExpensiveConstructionCalls.Add("LoadAssetBlocking");

FJsonArray Violations;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetGraphNodes(PackagePath, "UserConstructionScript");

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		bool bFlagged = ExpensiveConstructionCalls.Contains(Node.TargetMemberName);
		bool bDmiInLoop = Node.TargetMemberName == "CreateDynamicMaterialInstance"
			&& BlueprintAudit::IsInsideLoopBody(PackagePath, Node.NodeGuid);

		if (!bFlagged && !bDmiInLoop)
		{
			continue;
		}

		FJsonObject Finding;
		Finding.SetStringField("package", PackagePath);
		Finding.SetStringField("nodeClass", Node.NodeClass);
		Finding.SetStringField("function", Node.TargetMemberName);
		Finding.SetBoolField("dmiInsideLoop", bDmiInLoop);
		Violations.AddObject(Finding);
		UE_LOGFMT(LogAngelscript, Warning, "Expensive ConstructionScript node {} in {}.", Node.TargetMemberName, PackagePath);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("constructionViolations", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited ConstructionScripts across {} Blueprints; found {} expensive or unsafe nodes.", AuditedBlueprints, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
