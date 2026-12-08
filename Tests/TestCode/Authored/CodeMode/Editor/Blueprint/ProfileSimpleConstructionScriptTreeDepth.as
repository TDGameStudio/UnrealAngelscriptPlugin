/**
 * @version v1
 * @summary Audits SimpleConstructionScript component trees for excessive attachment depth, empty scene wrappers, and ticking SCS components.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * profile-simple-construction-script-tree-depth
 */
/**
 * @begin profile-simple-construction-script-tree-depth
 * @summary Inspects SCS nodes via BlueprintAudit::GetSCSNodes to flag deep attachment chains and redundant SceneComponent nesting.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Blueprints"), BlueprintAssets, true);

const int32 MaxRecommendedDepth = 6;
FJsonArray DeepHierarchies;
int32 AuditedBlueprints = 0;
int32 TotalScsNodes = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintScsNodeInfo> ScsNodes = BlueprintAudit::GetSCSNodes(PackagePath);
	TotalScsNodes += ScsNodes.Num();

	int32 MaxDepth = 0;
	int32 EmptySceneWrappers = 0;
	int32 TickingComponents = 0;

	for (int32 NodeIdx = 0; NodeIdx < ScsNodes.Num(); ++NodeIdx)
	{
		FBlueprintScsNodeInfo Node = ScsNodes[NodeIdx];
		if (Node.HierarchyDepth > MaxDepth)
		{
			MaxDepth = Node.HierarchyDepth;
		}
		if (Node.ComponentClassName == "SceneComponent" && Node.ChildCount == 1 && !Node.bIsRootNode)
		{
			EmptySceneWrappers += 1;
		}
		if (Node.bCanEverTick && Node.bStartWithTickEnabled)
		{
			TickingComponents += 1;
		}
	}

	if (MaxDepth > MaxRecommendedDepth || EmptySceneWrappers >= 2 || TickingComponents >= 4)
	{
		FJsonObject Entry;
		Entry.SetStringField("package", PackagePath);
		Entry.SetNumberField("scsNodeCount", ScsNodes.Num());
		Entry.SetNumberField("maxHierarchyDepth", MaxDepth);
		Entry.SetNumberField("emptySceneWrappers", EmptySceneWrappers);
		Entry.SetNumberField("tickingScsComponents", TickingComponents);
		DeepHierarchies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("totalScsNodes", TotalScsNodes);
Report.SetNumberField("flaggedBlueprints", DeepHierarchies.Num());
Report.SetArrayField("flagged", DeepHierarchies);

UE_LOGFMT(LogAngelscript, Log, "Audited {} SCS nodes across {} Blueprints; flagged {} hierarchy or tick issues.", TotalScsNodes, AuditedBlueprints, DeepHierarchies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
