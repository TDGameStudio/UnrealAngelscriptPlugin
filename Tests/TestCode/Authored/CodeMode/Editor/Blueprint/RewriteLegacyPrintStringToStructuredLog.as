/**
 * @version v1
 * @summary Batch rewrites Kismet PrintString nodes into structured project logging calls while preserving message and execution wiring.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * rewrite-legacy-print-string-to-structured-log
 */
/**
 * @begin rewrite-legacy-print-string-to-structured-log
 * @summary Replaces UKismetSystemLibrary PrintString nodes across gameplay Blueprints with structured logging calls that respect shipping log categories.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

UClass LogLibClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.ProjectLogLibrary");
UFunction StructuredLogFn = LogLibClass != nullptr ? LogLibClass.FindFunctionByName(FName("LogGameplayMessage")) : nullptr;

int32 RewrittenCount = 0;
int32 ModifiedBlueprints = 0;
FJsonArray RewrittenNodes;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || StructuredLogFn == nullptr)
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
			UK2Node_CallFunction PrintNode = Cast<UK2Node_CallFunction>(Nodes[NIdx]);
			if (PrintNode == nullptr)
			{
				continue;
			}

			if (PrintNode.FunctionReference.GetMemberName() != FName("PrintString"))
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UK2Node_CallFunction LogNode = NewObject<UK2Node_CallFunction>(Graph);
			LogNode.SetFromFunction(StructuredLogFn);
			LogNode.NodePosX = PrintNode.NodePosX;
			LogNode.NodePosY = PrintNode.NodePosY;
			Graph.AddNode(LogNode, false, false);
			LogNode.AllocateDefaultPins();

			UEdGraphPin OldExecIn = PrintNode.FindPin(FName("execute"));
			UEdGraphPin NewExecIn = LogNode.FindPin(FName("execute"));
			if (OldExecIn != nullptr && NewExecIn != nullptr)
			{
				for (int32 LIdx = 0; LIdx < OldExecIn.LinkedTo.Num(); ++LIdx)
				{
					NewExecIn.MakeLinkTo(OldExecIn.LinkedTo[LIdx]);
				}
			}

			UEdGraphPin OldExecOut = PrintNode.FindPin(FName("then"));
			UEdGraphPin NewExecOut = LogNode.FindPin(FName("then"));
			if (OldExecOut != nullptr && NewExecOut != nullptr)
			{
				for (int32 LIdx = 0; LIdx < OldExecOut.LinkedTo.Num(); ++LIdx)
				{
					NewExecOut.MakeLinkTo(OldExecOut.LinkedTo[LIdx]);
				}
			}

			UEdGraphPin OldMsgPin = PrintNode.FindPin(FName("InString"));
			UEdGraphPin NewMsgPin = LogNode.FindPin(FName("Message"));
			if (OldMsgPin != nullptr && NewMsgPin != nullptr)
			{
				if (OldMsgPin.LinkedTo.Num() > 0)
				{
					NewMsgPin.MakeLinkTo(OldMsgPin.LinkedTo[0]);
				}
				else
				{
					NewMsgPin.DefaultValue = OldMsgPin.DefaultValue;
				}
			}

			UEdGraphPin CategoryPin = LogNode.FindPin(FName("Category"));
			if (CategoryPin != nullptr)
			{
				CategoryPin.DefaultValue = Asset.AssetName.ToString();
			}

			PrintNode.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, PrintNode, true);
			bMutated = true;
			RewrittenCount += 1;

			FJsonObject Item;
			Item.SetStringField("blueprint", Asset.PackageName.ToString());
			Item.SetStringField("graph", Graph.GetName());
			RewrittenNodes.AddObject(Item);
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
Report.SetNumberField("rewrittenPrintNodes", RewrittenCount);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("rewrittenNodes", RewrittenNodes);

UE_LOGFMT(LogAngelscript, Log, "Rewrote {} PrintString nodes into structured logs across {} Blueprints.", RewrittenCount, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
