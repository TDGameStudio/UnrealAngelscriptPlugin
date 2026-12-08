/**
 * @version v1
 * @summary Migrates a Blueprint-added SCS component onto an inherited AngelScript default subobject while preserving template overrides and graph getters.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * migrate-bp-component-to-inherited-as-component
 */
/**
 * @begin migrate-bp-component-to-inherited-as-component
 * @summary Copies property overrides from a redundant Blueprint USCS_Node onto the inherited AngelScript component, rewires graph getters, and removes the SCS node.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

FName LegacySCSName = FName("BP_HealthComponent");
FName InheritedASName = FName("HealthComponent");

int32 MigratedBlueprints = 0;
int32 RewiredVarNodes = 0;
int32 CopiedOverrides = 0;
FJsonArray MigrationEntries;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.SimpleConstructionScript == nullptr || BP.GeneratedClass == nullptr)
	{
		continue;
	}

	USCS_Node LegacyNode = BP.SimpleConstructionScript.FindSCSNode(LegacySCSName);
	if (LegacyNode == nullptr || LegacyNode.ComponentTemplate == nullptr)
	{
		continue;
	}

	UObject CDO = BP.GeneratedClass.GetDefaultObject(false);
	UObject InheritedComp = CDO != nullptr ? Reflection::GetObjectPropertyValue(CDO, InheritedASName.ToString()) : nullptr;
	if (InheritedComp == nullptr)
	{
		continue;
	}

	TArray<FPropertyDiffEntry> CompDiffs;
	Reflection::DiffAgainstArchetype(LegacyNode.ComponentTemplate, CompDiffs);

	BP.Modify();
	InheritedComp.Modify();
	int32 CopiedInBP = 0;
	for (int32 DIdx = 0; DIdx < CompDiffs.Num(); ++DIdx)
	{
		if (CodeMode::Reflection::SetPropertyText(InheritedComp, CompDiffs[DIdx].PropertyName, CompDiffs[DIdx].CurrentValueText))
		{
			CopiedInBP += 1;
			CopiedOverrides += 1;
		}
	}

	int32 RewiredInBP = 0;
	TArray<UEdGraph> Graphs;
	BP.GetAllGraphs(Graphs);
	for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
	{
		UEdGraph Graph = Graphs[GIdx];
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UK2Node_VariableGet VarGet = Cast<UK2Node_VariableGet>(Graph.Nodes[NIdx]);
			if (VarGet != nullptr && VarGet.VariableReference.GetMemberName() == LegacySCSName)
			{
				VarGet.VariableReference.SetSelfMember(InheritedASName);
				VarGet.ReconstructNode();
				RewiredInBP += 1;
				RewiredVarNodes += 1;
			}
		}
	}

	BP.SimpleConstructionScript.RemoveNodeAndPromoteChildren(LegacyNode);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);
	MigratedBlueprints += 1;

	FJsonObject Entry;
	Entry.SetStringField("blueprint", Asset.PackageName.ToString());
	Entry.SetNumberField("copiedOverrides", CopiedInBP);
	Entry.SetNumberField("rewiredGetters", RewiredInBP);
	MigrationEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("migratedBlueprints", MigratedBlueprints);
Report.SetNumberField("copiedOverrides", CopiedOverrides);
Report.SetNumberField("rewiredVarNodes", RewiredVarNodes);
Report.SetArrayField("entries", MigrationEntries);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} Blueprints from SCS {} to inherited {} ({} overrides copied, {} getters rewired).", MigratedBlueprints, LegacySCSName, InheritedASName, CopiedOverrides, RewiredVarNodes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
