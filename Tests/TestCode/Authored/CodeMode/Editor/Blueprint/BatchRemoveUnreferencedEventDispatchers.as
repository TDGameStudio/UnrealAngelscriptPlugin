/**
 * @version v1
 * @summary Batch removes unreferenced Blueprint Event Dispatchers whose multicast delegates have zero bind, assign, or call sites across the project.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-remove-unreferenced-event-dispatchers
 */
/**
 * @begin batch-remove-unreferenced-event-dispatchers
 * @summary Detects unused multicast delegate variables and signature graphs across Blueprints and their AssetRegistry referencers, then deletes them safely.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

int32 RemovedDispatchers = 0;
int32 ModifiedBlueprints = 0;
FJsonArray RemovedEntries;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint") && Asset.AssetClassPath.AssetName != FName("WidgetBlueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<FName> CandidateDispatchers;
	for (int32 VIdx = 0; VIdx < BP.NewVariables.Num(); ++VIdx)
	{
		if (BP.NewVariables[VIdx].VarType.PinCategory == FName("mcdelegate"))
		{
			CandidateDispatchers.Add(BP.NewVariables[VIdx].VarName);
		}
	}

	if (CandidateDispatchers.Num() == 0)
	{
		continue;
	}

	TSet<FName> ReferencedDispatchers;
	TArray<UEdGraph> OwnerGraphs;
	BP.GetAllGraphs(OwnerGraphs);
	for (int32 GIdx = 0; GIdx < OwnerGraphs.Num(); ++GIdx)
	{
		UEdGraph Graph = OwnerGraphs[GIdx];
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UK2Node_BaseMCDelegate DelegateNode = Cast<UK2Node_BaseMCDelegate>(Graph.Nodes[NIdx]);
			if (DelegateNode != nullptr)
			{
				ReferencedDispatchers.Add(DelegateNode.DelegateReference.GetMemberName());
			}
		}
	}

	TArray<FName> ReferencerPkgs;
	IAssetRegistry::GetReferencers(Asset.PackageName, RefOptions, ReferencerPkgs);
	for (int32 RIdx = 0; RIdx < ReferencerPkgs.Num(); ++RIdx)
	{
		TArray<FBlueprintNodeInfo> ExtNodes = BlueprintAudit::GetAllNodes(ReferencerPkgs[RIdx].ToString());
		for (int32 EIdx = 0; EIdx < ExtNodes.Num(); ++EIdx)
		{
			if (ExtNodes[EIdx].NodeClass.Contains("Delegate"))
			{
				ReferencedDispatchers.Add(FName(ExtNodes[EIdx].TargetMemberName));
			}
		}
	}

	bool bMutated = false;
	for (int32 CIdx = 0; CIdx < CandidateDispatchers.Num(); ++CIdx)
	{
		FName DispatcherName = CandidateDispatchers[CIdx];
		if (ReferencedDispatchers.Contains(DispatcherName))
		{
			continue;
		}

		BP.Modify();
		UEdGraph SigGraph = FBlueprintEditorUtils::GetDelegateSignatureGraphByName(BP, DispatcherName);
		if (SigGraph != nullptr)
		{
			FBlueprintEditorUtils::RemoveGraph(BP, SigGraph, EGraphRemoveFlags::Default);
		}
		FBlueprintEditorUtils::RemoveMemberVariable(BP, DispatcherName);
		bMutated = true;
		RemovedDispatchers += 1;

		FJsonObject Item;
		Item.SetStringField("blueprint", Asset.PackageName.ToString());
		Item.SetStringField("removedDispatcher", DispatcherName.ToString());
		RemovedEntries.AddObject(Item);
	}

	if (bMutated)
	{
		ModifiedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);
	}
}

FJsonObject Report;
Report.SetNumberField("removedDispatchers", RemovedDispatchers);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("removedEntries", RemovedEntries);

UE_LOGFMT(LogAngelscript, Log, "Removed {} unreferenced Event Dispatchers across {} Blueprints.", RemovedDispatchers, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
