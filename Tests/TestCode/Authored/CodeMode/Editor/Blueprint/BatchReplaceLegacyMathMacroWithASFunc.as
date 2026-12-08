/**
 * @version v1
 * @summary Batch replaces repeated Blueprint math macro instances with a single compiled AngelScript UFunction call node.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-replace-legacy-math-macro-with-as-func
 */
/**
 * @begin batch-replace-legacy-math-macro-with-as-func
 * @summary Finds legacy vector angle math UK2Node_MacroInstance nodes in Blueprints and replaces them with a compiled AngelScript helper UFunction.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Combat"), Assets, true);

UClass MathLibClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.CombatMathLibrary");
UFunction SignedAngleFn = MathLibClass != nullptr ? MathLibClass.FindFunctionByName(FName("ComputeSignedYawAngleDeg")) : nullptr;

int32 ReplacedMacros = 0;
int32 ModifiedBlueprints = 0;
FJsonArray UpdatedGraphs;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || SignedAngleFn == nullptr)
	{
		continue;
	}

	TArray<UEdGraph> Graphs;
	BP.GetAllGraphs(Graphs);
	bool bMutated = false;

	for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
	{
		UEdGraph Graph = Graphs[GIdx];
		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_MacroInstance MacroNode = Cast<UK2Node_MacroInstance>(Nodes[NIdx]);
			if (MacroNode == nullptr || MacroNode.GetMacroGraph() == nullptr)
			{
				continue;
			}

			if (MacroNode.GetMacroGraph().GetName() != "Macro_SignedYawBetweenVectors")
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UK2Node_CallFunction CallNode = NewObject<UK2Node_CallFunction>(Graph);
			CallNode.SetFromFunction(SignedAngleFn);
			CallNode.NodePosX = MacroNode.NodePosX;
			CallNode.NodePosY = MacroNode.NodePosY;
			Graph.AddNode(CallNode, false, false);
			CallNode.AllocateDefaultPins();

			for (int32 PIdx = 0; PIdx < MacroNode.Pins.Num(); ++PIdx)
			{
				UEdGraphPin OldPin = MacroNode.Pins[PIdx];
				UEdGraphPin NewPin = CallNode.FindPin(OldPin.PinName);
				if (NewPin == nullptr)
				{
					continue;
				}
				if (OldPin.LinkedTo.Num() > 0)
				{
					for (int32 LIdx = 0; LIdx < OldPin.LinkedTo.Num(); ++LIdx)
					{
						NewPin.MakeLinkTo(OldPin.LinkedTo[LIdx]);
					}
				}
				else if (!OldPin.DefaultValue.IsEmpty())
				{
					NewPin.DefaultValue = OldPin.DefaultValue;
				}
			}

			MacroNode.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, MacroNode, true);
			bMutated = true;
			ReplacedMacros += 1;

			FJsonObject Rec;
			Rec.SetStringField("blueprint", Asset.PackageName.ToString());
			Rec.SetStringField("graph", Graph.GetName());
			UpdatedGraphs.AddObject(Rec);
		}
	}

	if (bMutated)
	{
		ModifiedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);
	}
}

FJsonObject Report;
Report.SetNumberField("replacedMacros", ReplacedMacros);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("updatedGraphs", UpdatedGraphs);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} Macro_SignedYawBetweenVectors instances with compiled AngelScript calls across {} Blueprints.", ReplacedMacros, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
