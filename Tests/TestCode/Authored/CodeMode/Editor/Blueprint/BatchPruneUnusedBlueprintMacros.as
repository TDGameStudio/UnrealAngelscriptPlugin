/**
 * @version v1
 * @summary Batch prunes unused local Blueprint MacroGraphs that are never instantiated by any UK2Node_MacroInstance in the owning Blueprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-prune-unused-blueprint-macros
 */
/**
 * @begin batch-prune-unused-blueprint-macros
 * @summary Scans UBlueprint MacroGraphs for unreferenced local macros, removes dead macro graphs via FBlueprintEditorUtils, and reports freed node counts.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 RemovedMacros = 0;
int32 FreedNodeCount = 0;
int32 ModifiedBlueprints = 0;
FJsonArray PrunedMacros;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.BlueprintType == BPTYPE_MacroLibrary || BP.MacroGraphs.Num() == 0)
	{
		continue;
	}

	TSet<FName> UsedMacroNames;
	TArray<UEdGraph> AllGraphs;
	BP.GetAllGraphs(AllGraphs);
	for (int32 GIdx = 0; GIdx < AllGraphs.Num(); ++GIdx)
	{
		UEdGraph Graph = AllGraphs[GIdx];
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UK2Node_MacroInstance MacroInst = Cast<UK2Node_MacroInstance>(Graph.Nodes[NIdx]);
			if (MacroInst != nullptr && MacroInst.GetMacroGraph() != nullptr)
			{
				UsedMacroNames.Add(MacroInst.GetMacroGraph().GetFName());
			}
		}
	}

	TArray<UEdGraph> UnusedMacroGraphs;
	for (int32 MIdx = 0; MIdx < BP.MacroGraphs.Num(); ++MIdx)
	{
		UEdGraph MacroGraph = BP.MacroGraphs[MIdx];
		if (MacroGraph != nullptr && !UsedMacroNames.Contains(MacroGraph.GetFName()))
		{
			UnusedMacroGraphs.Add(MacroGraph);
		}
	}

	if (UnusedMacroGraphs.Num() == 0)
	{
		continue;
	}

	BP.Modify();
	for (int32 UIdx = 0; UIdx < UnusedMacroGraphs.Num(); ++UIdx)
	{
		UEdGraph DeadMacro = UnusedMacroGraphs[UIdx];
		int32 NodeCount = DeadMacro.Nodes.Num();
		FString MacroName = DeadMacro.GetName();
		FBlueprintEditorUtils::RemoveGraph(BP, DeadMacro, EGraphRemoveFlags::Default);

		RemovedMacros += 1;
		FreedNodeCount += NodeCount;

		FJsonObject Entry;
		Entry.SetStringField("blueprint", Asset.PackageName.ToString());
		Entry.SetStringField("macroName", MacroName);
		Entry.SetNumberField("freedNodes", NodeCount);
		PrunedMacros.AddObject(Entry);
	}

	ModifiedBlueprints += 1;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);
}

FJsonObject Report;
Report.SetNumberField("removedMacros", RemovedMacros);
Report.SetNumberField("freedNodeCount", FreedNodeCount);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("prunedMacros", PrunedMacros);

UE_LOGFMT(LogAngelscript, Log, "Pruned {} unused local macros ({} graph nodes freed) across {} Blueprints.", RemovedMacros, FreedNodeCount, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
