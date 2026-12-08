/**
 * @version v1
 * @summary Batch prunes unused local variables from Blueprint FunctionGraphs to reduce stack frame bloat and graph clutter.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-prune-unused-local-function-variables
 */
/**
 * @begin batch-prune-unused-local-function-variables
 * @summary Inspects UK2Node_FunctionEntry local variable declarations across Blueprint functions and removes those with zero getter or setter nodes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 ScannedFunctions = 0;
int32 PrunedLocals = 0;
int32 ModifiedBlueprints = 0;
FJsonArray PrunedEntries;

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

	bool bMutated = false;
	for (int32 FIdx = 0; FIdx < BP.FunctionGraphs.Num(); ++FIdx)
	{
		UEdGraph FuncGraph = BP.FunctionGraphs[FIdx];
		if (FuncGraph == nullptr)
		{
			continue;
		}
		ScannedFunctions += 1;

		UK2Node_FunctionEntry EntryNode = nullptr;
		TSet<FName> ReferencedLocalNames;

		for (int32 NIdx = 0; NIdx < FuncGraph.Nodes.Num(); ++NIdx)
		{
			UK2Node_FunctionEntry CandidateEntry = Cast<UK2Node_FunctionEntry>(FuncGraph.Nodes[NIdx]);
			if (CandidateEntry != nullptr)
			{
				EntryNode = CandidateEntry;
			}

			UK2Node_Variable VarNode = Cast<UK2Node_Variable>(FuncGraph.Nodes[NIdx]);
			if (VarNode != nullptr && VarNode.VariableReference.IsLocalScope())
			{
				ReferencedLocalNames.Add(VarNode.VariableReference.GetMemberName());
			}
		}

		if (EntryNode == nullptr)
		{
			continue;
		}

		TArray<FName> UnusedLocals;
		for (int32 LIdx = 0; LIdx < EntryNode.LocalVariables.Num(); ++LIdx)
		{
			FName LocalName = EntryNode.LocalVariables[LIdx].VarName;
			if (!ReferencedLocalNames.Contains(LocalName))
			{
				UnusedLocals.Add(LocalName);
			}
		}

		if (UnusedLocals.Num() == 0)
		{
			continue;
		}

		BP.Modify();
		FuncGraph.Modify();
		FJsonArray RemovedList;
		for (int32 UIdx = 0; UIdx < UnusedLocals.Num(); ++UIdx)
		{
			FBlueprintEditorUtils::RemoveLocalVariable(BP, FuncGraph, UnusedLocals[UIdx]);
			RemovedList.AddString(UnusedLocals[UIdx].ToString());
			PrunedLocals += 1;
		}

		bMutated = true;
		FJsonObject Record;
		Record.SetStringField("blueprint", Asset.PackageName.ToString());
		Record.SetStringField("functionGraph", FuncGraph.GetName());
		Record.SetArrayField("prunedLocals", RemovedList);
		PrunedEntries.AddObject(Record);
	}

	if (bMutated)
	{
		ModifiedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedFunctions", ScannedFunctions);
Report.SetNumberField("prunedLocals", PrunedLocals);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("prunedEntries", PrunedEntries);

UE_LOGFMT(LogAngelscript, Log, "Pruned {} unused local variables across {} Blueprint functions in {} Blueprints.", PrunedLocals, ScannedFunctions, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
