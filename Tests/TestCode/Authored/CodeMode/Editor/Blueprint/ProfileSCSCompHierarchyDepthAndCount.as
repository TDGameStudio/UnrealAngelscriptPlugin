/**
 * @version v1
 * @summary Audits Actor Blueprints for excessive SCS component counts or deep scene attachment hierarchies that degrade spawn cost.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * profile-scs-comp-hierarchy-depth-and-count
 */
/**
 * @begin profile-scs-comp-hierarchy-depth-and-count
 * @summary Computes total SCS node count and maximum attachment depth per Blueprint to flag prefabs exceeding complexity budgets.
 * @topic CodeMode
 */
const int32 MaxSCSComponents = 40;
const int32 MaxAttachDepth = 8;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray BloatedPrefabs;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<USCS_Node> Nodes;
	BlueprintAudit::GetSCSNodes(BP, Nodes);
	int32 NodeCount = Nodes.Num();
	int32 MaxDepth = BlueprintAudit::CalcSCSMaxHierarchyDepth(BP);

	if (NodeCount > MaxSCSComponents || MaxDepth > MaxAttachDepth)
	{
		FJsonObject Item;
		Item.SetStringField("blueprintPath", BP.GetPathName());
		Item.SetNumberField("scsNodeCount", NodeCount);
		Item.SetNumberField("maxHierarchyDepth", MaxDepth);
		BloatedPrefabs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("maxAllowedComponents", MaxSCSComponents);
Report.SetNumberField("maxAllowedDepth", MaxAttachDepth);
Report.SetNumberField("bloatedPrefabCount", BloatedPrefabs.Num());
Report.SetArrayField("bloatedPrefabs", BloatedPrefabs);

UE_LOGFMT(LogAngelscript, Log, "SCS complexity audit complete: {} Blueprints exceeded {} components or depth {}.", BloatedPrefabs.Num(), MaxSCSComponents, MaxAttachDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
