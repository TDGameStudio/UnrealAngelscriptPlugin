/**
 * @version v1
 * @summary Batch deletes unreferenced private Blueprint helper functions that have zero internal call sites and are not interface or event overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-delete-unreferenced-private-functions
 */
/**
 * @begin batch-delete-unreferenced-private-functions
 * @summary Scans private Blueprint FunctionGraphs for zero internal UK2Node_CallFunction references and removes dead graphs via FBlueprintEditorUtils.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

int32 DeletedFunctions = 0;
int32 ModifiedBlueprints = 0;
FJsonArray DeletedList;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TSet<FName> CalledMemberFunctions;
	TArray<UEdGraph> AllGraphs;
	BP.GetAllGraphs(AllGraphs);
	for (int32 GIdx = 0; GIdx < AllGraphs.Num(); ++GIdx)
	{
		UEdGraph Graph = AllGraphs[GIdx];
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(Graph.Nodes[NIdx]);
			if (CallNode != nullptr)
			{
				CalledMemberFunctions.Add(CallNode.FunctionReference.GetMemberName());
			}
		}
	}

	TArray<UEdGraph> DeadGraphs;
	for (int32 FIdx = 0; FIdx < BP.FunctionGraphs.Num(); ++FIdx)
	{
		UEdGraph FuncGraph = BP.FunctionGraphs[FIdx];
		if (FuncGraph == nullptr || FuncGraph.GetFName() == FName("UserConstructionScript"))
		{
			continue;
		}

		UK2Node_FunctionEntry EntryNode = nullptr;
		for (int32 NIdx = 0; NIdx < FuncGraph.Nodes.Num(); ++NIdx)
		{
			EntryNode = Cast<UK2Node_FunctionEntry>(FuncGraph.Nodes[NIdx]);
			if (EntryNode != nullptr)
			{
				break;
			}
		}

		if (EntryNode == nullptr)
		{
			continue;
		}

		bool bIsPrivate = (EntryNode.GetExtraFlags() & FUNC_Private) != 0;
		bool bIsInterfaceOrEvent = (EntryNode.GetExtraFlags() & (FUNC_BlueprintEvent | FUNC_Event)) != 0;
		if (!bIsPrivate || bIsInterfaceOrEvent)
		{
			continue;
		}

		if (!CalledMemberFunctions.Contains(FuncGraph.GetFName()))
		{
			DeadGraphs.Add(FuncGraph);
		}
	}

	if (DeadGraphs.Num() == 0)
	{
		continue;
	}

	BP.Modify();
	for (int32 DIdx = 0; DIdx < DeadGraphs.Num(); ++DIdx)
	{
		FString GraphName = DeadGraphs[DIdx].GetName();
		FBlueprintEditorUtils::RemoveGraph(BP, DeadGraphs[DIdx], EGraphRemoveFlags::Recompile);
		DeletedFunctions += 1;

		FJsonObject Item;
		Item.SetStringField("blueprint", Asset.PackageName.ToString());
		Item.SetStringField("deletedPrivateFunction", GraphName);
		DeletedList.AddObject(Item);
	}

	ModifiedBlueprints += 1;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
}

FJsonObject Report;
Report.SetNumberField("deletedPrivateFunctions", DeletedFunctions);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("deletedList", DeletedList);

UE_LOGFMT(LogAngelscript, Log, "Deleted {} unreferenced private functions across {} Blueprints.", DeletedFunctions, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
