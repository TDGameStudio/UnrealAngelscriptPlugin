/**
 * @version v1
 * @summary Rewires orphaned UEdGraphPin connections on UK2Node_CallFunction nodes after C++ or AngelScript parameter renames.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * rewire-renamed-function-pin-names-in-graphs
 */
/**
 * @begin rewire-renamed-function-pin-names-in-graphs
 * @summary Finds orphaned pins on renamed function call nodes, transfers their links and defaults to the new pin names, and reconstructs each node.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FName TargetFunctionName = FName("ApplyStatusEffect");
TMap<FString, FString> PinRenameMap;
PinRenameMap.Add("EffectDuration", "DurationSeconds");
PinRenameMap.Add("bRefreshStacks", "bResetExistingTimer");
PinRenameMap.Add("InstigatorActor", "SourceActor");

int32 NodesRepaired = 0;
int32 PinsRemapped = 0;
int32 ModifiedBlueprints = 0;
FJsonArray RepairDetails;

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

	TArray<UEdGraph> Graphs;
	BP.GetAllGraphs(Graphs);
	bool bMutated = false;

	for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
	{
		UEdGraph Graph = Graphs[GIdx];
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(Graph.Nodes[NIdx]);
			if (CallNode == nullptr || CallNode.FunctionReference.GetMemberName() != TargetFunctionName)
			{
				continue;
			}

			int32 RemappedOnNode = 0;
			for (int32 PIdx = 0; PIdx < CallNode.Pins.Num(); ++PIdx)
			{
				UEdGraphPin OldPin = CallNode.Pins[PIdx];
				if (!OldPin.bOrphanedPin)
				{
					continue;
				}

				FString NewPinName;
				if (!PinRenameMap.Find(OldPin.PinName.ToString(), NewPinName))
				{
					continue;
				}

				UEdGraphPin NewPin = CallNode.FindPin(FName(NewPinName));
				if (NewPin == nullptr)
				{
					continue;
				}

				BP.Modify();
				Graph.Modify();

				if (OldPin.LinkedTo.Num() > 0)
				{
					TArray<UEdGraphPin> Links = OldPin.LinkedTo;
					for (int32 LIdx = 0; LIdx < Links.Num(); ++LIdx)
					{
						NewPin.MakeLinkTo(Links[LIdx]);
					}
					OldPin.BreakAllPinLinks();
				}
				else if (!OldPin.DefaultValue.IsEmpty())
				{
					NewPin.DefaultValue = OldPin.DefaultValue;
				}

				RemappedOnNode += 1;
				PinsRemapped += 1;
			}

			if (RemappedOnNode > 0)
			{
				CallNode.ReconstructNode();
				NodesRepaired += 1;
				bMutated = true;

				FJsonObject Detail;
				Detail.SetStringField("blueprint", Asset.PackageName.ToString());
				Detail.SetStringField("graph", Graph.GetName());
				Detail.SetNumberField("pinsRemapped", RemappedOnNode);
				RepairDetails.AddObject(Detail);
			}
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
Report.SetStringField("targetFunction", TargetFunctionName.ToString());
Report.SetNumberField("nodesRepaired", NodesRepaired);
Report.SetNumberField("pinsRemapped", PinsRemapped);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("repairs", RepairDetails);

UE_LOGFMT(LogAngelscript, Log, "Repaired {} call nodes ({} orphaned pins remapped) across {} Blueprints.", NodesRepaired, PinsRemapped, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
