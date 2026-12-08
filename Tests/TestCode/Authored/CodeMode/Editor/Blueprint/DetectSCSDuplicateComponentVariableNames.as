/**
 * @version v1
 * @summary Detects duplicate or shadowed SCS component variable names across Actor Blueprint inheritance hierarchies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-scs-duplicate-component-variable-names
 */
/**
 * @begin detect-scs-duplicate-component-variable-names
 * @summary Collects SCS node variable names per Blueprint and flags duplicate names or collisions with inherited parent SCS components.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray Collisions;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<USCS_Node> AllNodes;
	BlueprintAudit::GetSCSNodes(BP, AllNodes);

	TMap<FName, int32> NameCounts;
	for (int32 NodeIndex = 0; NodeIndex < AllNodes.Num(); ++NodeIndex)
	{
		USCS_Node Node = AllNodes[NodeIndex];
		if (Node == nullptr)
		{
			continue;
		}

		FName VarName = Node.GetVariableName();
		if (NameCounts.Contains(VarName))
		{
			NameCounts[VarName] = NameCounts[VarName] + 1;
		}
		else
		{
			NameCounts.Add(VarName, 1);
		}
	}

	for (auto& __Pair : NameCounts)
	{
		auto MapKey = __Pair.Key;
		auto MapValue = __Pair.Value;
		if (MapValue > 1)
		{
			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetStringField("duplicateVariableName", MapKey.ToString());
			Item.SetNumberField("occurrenceCount", MapValue);
			Collisions.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

if (Collisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} duplicate SCS component variable names across project Blueprints.", Collisions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No duplicate SCS component variable names were detected.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
