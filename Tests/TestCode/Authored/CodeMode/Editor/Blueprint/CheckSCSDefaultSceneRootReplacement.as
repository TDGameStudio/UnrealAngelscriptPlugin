/**
 * @version v1
 * @summary Detects Actor Blueprints retaining DefaultSceneRoot above a single movable child component, creating redundant transform updates.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-default-scene-root-replacement
 */
/**
 * @begin check-scs-default-scene-root-replacement
 * @summary Scans Blueprint SCS trees for DefaultSceneRoot nodes that wrap only a single child scene component and can be flattened.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), BlueprintAssets, true);

FJsonArray RedundantRoots;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	AuditedBlueprints += 1;
	TArray<USCS_Node> Nodes;
	BlueprintAudit::GetSCSNodes(BP, Nodes);

	bool bHasDefaultRoot = false;
	int32 RootChildCount = 0;
	FString SingleChildName = "";

	for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
	{
		USCS_Node Node = Nodes[NodeIndex];
		if (Node == nullptr)
		{
			continue;
		}

		if (Node.GetVariableName() == FName("DefaultSceneRoot"))
		{
			bHasDefaultRoot = true;
		}
		else if (Node.ParentComponentOrVariableName == FName("DefaultSceneRoot"))
		{
			RootChildCount += 1;
			SingleChildName = Node.GetVariableName().ToString();
		}
	}

	if (bHasDefaultRoot && RootChildCount == 1)
	{
		FJsonObject Item;
		Item.SetStringField("blueprintPath", BP.GetPathName());
		Item.SetStringField("soleChildComponent", SingleChildName);
		RedundantRoots.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedPropBlueprints", AuditedBlueprints);
Report.SetNumberField("redundantRootCount", RedundantRoots.Num());
Report.SetArrayField("redundantRoots", RedundantRoots);

UE_LOGFMT(LogAngelscript, Log, "Audited {} prop Blueprints; {} retain a redundant DefaultSceneRoot above a single child.", AuditedBlueprints, RedundantRoots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
