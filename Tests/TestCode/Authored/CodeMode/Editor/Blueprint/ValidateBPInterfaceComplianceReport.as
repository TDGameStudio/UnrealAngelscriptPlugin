/**
 * @version v1
 * @summary Inspects Blueprint assets implementing project interfaces to flag stubbed interface functions with no executable graph logic.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * validate-bp-interface-compliance-report
 */
/**
 * @begin validate-bp-interface-compliance-report
 * @summary Loads Gameplay Blueprints, inspects BlueprintAudit::GetAllNodes for interface event/function graphs, and flags empty stub implementations.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), BlueprintAssets, true);

FJsonArray StubbedImplementations;
int32 InspectedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	InspectedBlueprints += 1;
	TArray<FBlueprintGraphNodeInfo> Nodes;
	BlueprintAudit::GetAllNodes(BP, Nodes);

	TMap<FString, int32> GraphNodeCounts;
	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		if (Nodes[NIdx].bIsInterfaceGraph)
		{
			int32 Count = 0;
			GraphNodeCounts.Find(Nodes[NIdx].GraphName, Count);
			GraphNodeCounts.Add(Nodes[NIdx].GraphName, Count + 1);
		}
	}

	for (auto& __Pair : GraphNodeCounts)
	{
		auto MapKey = __Pair.Key;
		auto MapValue = __Pair.Value;
		if (MapValue <= 2)
		{
			FJsonObject Stub;
			Stub.SetStringField("blueprintPath", Asset.PackageName.ToString());
			Stub.SetStringField("interfaceGraph", MapKey);
			Stub.SetNumberField("nodeCount", MapValue);
			StubbedImplementations.AddObject(Stub);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedBlueprints", InspectedBlueprints);
Report.SetNumberField("stubbedInterfaceGraphCount", StubbedImplementations.Num());
Report.SetArrayField("stubbedImplementations", StubbedImplementations);

if (StubbedImplementations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} stubbed interface graph implementations across {} Blueprints.", StubbedImplementations.Num(), InspectedBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All interface graphs across {} inspected Gameplay Blueprints contain executable logic.", InspectedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
