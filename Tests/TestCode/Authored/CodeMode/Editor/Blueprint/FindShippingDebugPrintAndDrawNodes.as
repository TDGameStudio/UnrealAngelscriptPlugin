/**
 * @version v1
 * @summary Detects debug print and DrawDebug K2Nodes left inside shipping gameplay Blueprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * find-shipping-debug-print-and-draw-nodes
 */
/**
 * @begin find-shipping-debug-print-and-draw-nodes
 * @summary Scans gameplay Blueprints for PrintString, PrintText, and DrawDebug function nodes that should not ship in production builds.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Gameplay", BlueprintAssets, true);

TArray<FString> ForbiddenFunctions;
ForbiddenFunctions.Add("PrintString");
ForbiddenFunctions.Add("PrintText");
ForbiddenFunctions.Add("DrawDebugLine");
ForbiddenFunctions.Add("DrawDebugSphere");
ForbiddenFunctions.Add("DrawDebugBox");
ForbiddenFunctions.Add("DrawDebugString");
ForbiddenFunctions.Add("DrawDebugPoint");

FJsonArray Offenders;
int32 AuditedBlueprints = 0;
int32 TotalDebugNodes = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	FString PackagePath = f"{Asset.PackageName}";
	if (PackagePath.Contains("/Developers/") || PackagePath.Contains("/Debug/"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);
	FJsonArray FoundNodes;

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_CallFunction")
		{
			continue;
		}

		if (!ForbiddenFunctions.Contains(Node.TargetMemberName))
		{
			continue;
		}

		if (Node.bIsDevelopmentOnly && !Node.bHasActiveExecInput)
		{
			continue;
		}

		TotalDebugNodes += 1;
		FJsonObject NodeObj;
		NodeObj.SetStringField("graph", Node.GraphName);
		NodeObj.SetStringField("function", Node.TargetMemberName);
		NodeObj.SetBoolField("connected", Node.bHasActiveExecInput);
		FoundNodes.AddObject(NodeObj);
	}

	if (FoundNodes.Num() > 0)
	{
		FJsonObject BpObj;
		BpObj.SetStringField("package", PackagePath);
		BpObj.SetNumberField("debugNodeCount", FoundNodes.Num());
		BpObj.SetArrayField("nodes", FoundNodes);
		Offenders.AddObject(BpObj);
		Warning(f"Found {FoundNodes.Num()} debug print/draw nodes in shipping Blueprint {PackagePath}.");
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("offendingBlueprints", Offenders.Num());
Report.SetNumberField("totalDebugNodes", TotalDebugNodes);
Report.SetArrayField("offenders", Offenders);

Log(f"Audited {AuditedBlueprints} shipping Blueprints; found {TotalDebugNodes} Print/DrawDebug nodes across {Offenders.Num()} assets.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
