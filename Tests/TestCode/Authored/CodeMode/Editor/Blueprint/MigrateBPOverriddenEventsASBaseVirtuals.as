/**
 * @version v1
 * @summary Rebinds legacy Blueprint CustomEvent nodes to AngelScript parent BlueprintEvent overrides after class reparenting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * migrate-bp-overridden-events-as-base-virtuals
 */
/**
 * @begin migrate-bp-overridden-events-as-base-virtuals
 * @summary Replaces UK2Node_CustomEvent hooks that shadow newly inherited AngelScript BlueprintEvent methods with proper UK2Node_Event overrides.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Interactables"), Assets, true);

TSet<FName> VirtualEventHooks;
VirtualEventHooks.Add(FName("OnInteractionStarted"));
VirtualEventHooks.Add(FName("OnInteractionCanceled"));
VirtualEventHooks.Add(FName("OnHighlightStateChanged"));

int32 ReboundEvents = 0;
int32 ModifiedBlueprints = 0;
FJsonArray RebindRecords;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr)
	{
		continue;
	}

	bool bMutated = false;
	for (int32 GIdx = 0; GIdx < BP.UbergraphPages.Num(); ++GIdx)
	{
		UEdGraph Graph = BP.UbergraphPages[GIdx];
		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_CustomEvent CustomEvt = Cast<UK2Node_CustomEvent>(Nodes[NIdx]);
			if (CustomEvt == nullptr || !VirtualEventHooks.Contains(CustomEvt.CustomFunctionName))
			{
				continue;
			}

			UFunction ParentVirtual = BP.ParentClass.FindFunctionByName(CustomEvt.CustomFunctionName);
			if (ParentVirtual == nullptr)
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UK2Node_Event OverrideNode = NewObject<UK2Node_Event>(Graph);
			OverrideNode.EventReference.SetFromField(ParentVirtual, false);
			OverrideNode.bOverrideFunction = true;
			OverrideNode.NodePosX = CustomEvt.NodePosX;
			OverrideNode.NodePosY = CustomEvt.NodePosY;
			Graph.AddNode(OverrideNode, false, false);
			OverrideNode.AllocateDefaultPins();

			for (int32 PIdx = 0; PIdx < CustomEvt.Pins.Num(); ++PIdx)
			{
				UEdGraphPin OldPin = CustomEvt.Pins[PIdx];
				UEdGraphPin NewPin = OverrideNode.FindPin(OldPin.PinName);
				if (NewPin == nullptr)
				{
					continue;
				}
				for (int32 LIdx = 0; LIdx < OldPin.LinkedTo.Num(); ++LIdx)
				{
					NewPin.MakeLinkTo(OldPin.LinkedTo[LIdx]);
				}
			}

			CustomEvt.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, CustomEvt, true);
			bMutated = true;
			ReboundEvents += 1;

			FJsonObject Rec;
			Rec.SetStringField("blueprint", Asset.PackageName.ToString());
			Rec.SetStringField("eventName", ParentVirtual.GetName());
			RebindRecords.AddObject(Rec);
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
Report.SetNumberField("reboundEvents", ReboundEvents);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("rebindRecords", RebindRecords);

UE_LOGFMT(LogAngelscript, Log, "Rebound {} shadowed CustomEvents to AngelScript parent BlueprintEvent overrides across {} Blueprints.", ReboundEvents, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
