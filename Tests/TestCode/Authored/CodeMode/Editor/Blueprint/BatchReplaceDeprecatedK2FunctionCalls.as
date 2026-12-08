/**
 * @version v1
 * @summary Batch replaces deprecated UK2Node_CallFunction nodes with modern C++ or AngelScript equivalents while preserving pin connections.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-replace-deprecated-k2-function-calls
 */
/**
 * @begin batch-replace-deprecated-k2-function-calls
 * @summary Walks Blueprint graphs, swaps deprecated UK2Node_CallFunction nodes for mapped replacement functions, rewires pins, and marks structurally modified.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

TMap<FString, FString> LegacyToModernFuncMap;
LegacyToModernFuncMap.Add("K2_ApplyLegacyDamage", "ApplyStructuredDamage");
LegacyToModernFuncMap.Add("GetLegacyPlayerInventory", "GetInventorySubsystemComponent");
LegacyToModernFuncMap.Add("SpawnLegacyProjectile", "SpawnPooledProjectile");

bool bDryRun = false;
int32 ModifiedBlueprints = 0;
int32 ReplacedNodeCount = 0;
int32 FailedPinRewires = 0;
FJsonArray MigrationLog;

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

	TArray<UEdGraph> AllGraphs;
	BP.GetAllGraphs(AllGraphs);
	int32 ReplacedInBP = 0;

	for (int32 GIdx = 0; GIdx < AllGraphs.Num(); ++GIdx)
	{
		UEdGraph Graph = AllGraphs[GIdx];
		if (Graph == nullptr)
		{
			continue;
		}

		TArray<UEdGraphNode> SnapshotNodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < SnapshotNodes.Num(); ++NIdx)
		{
			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(SnapshotNodes[NIdx]);
			if (CallNode == nullptr)
			{
				continue;
			}

			FString LegacyName = CallNode.FunctionReference.GetMemberName().ToString();
			FString ReplacementName;
			if (!LegacyToModernFuncMap.Find(LegacyName, ReplacementName))
			{
				continue;
			}

			UFunction NewFunc = UGameplayStatics::StaticClass().FindFunctionByName(FName(ReplacementName));
			if (NewFunc == nullptr)
			{
				continue;
			}

			if (!bDryRun)
			{
				BP.Modify();
				Graph.Modify();

				UK2Node_CallFunction NewNode = NewObject<UK2Node_CallFunction>(Graph);
				NewNode.SetFromFunction(NewFunc);
				NewNode.NodePosX = CallNode.NodePosX;
				NewNode.NodePosY = CallNode.NodePosY;
				Graph.AddNode(NewNode, false, false);
				NewNode.AllocateDefaultPins();

				for (int32 PIdx = 0; PIdx < CallNode.Pins.Num(); ++PIdx)
				{
					UEdGraphPin OldPin = CallNode.Pins[PIdx];
					UEdGraphPin NewPin = NewNode.FindPin(OldPin.PinName);
					if (NewPin == nullptr)
					{
						if (OldPin.LinkedTo.Num() > 0)
						{
							FailedPinRewires += 1;
						}
						continue;
					}

					if (OldPin.LinkedTo.Num() > 0)
					{
						TArray<UEdGraphPin> LinkedTargets = OldPin.LinkedTo;
						for (int32 LIdx = 0; LIdx < LinkedTargets.Num(); ++LIdx)
						{
							NewPin.MakeLinkTo(LinkedTargets[LIdx]);
						}
					}
					else if (!OldPin.DefaultValue.IsEmpty())
					{
						NewPin.DefaultValue = OldPin.DefaultValue;
					}
				}

				CallNode.BreakAllNodeLinks();
				FBlueprintEditorUtils::RemoveNode(BP, CallNode, true);
			}

			ReplacedInBP += 1;
			ReplacedNodeCount += 1;

			FJsonObject Entry;
			Entry.SetStringField("blueprint", Asset.PackageName.ToString());
			Entry.SetStringField("graph", Graph.GetName());
			Entry.SetStringField("legacyFunction", LegacyName);
			Entry.SetStringField("replacementFunction", ReplacementName);
			MigrationLog.AddObject(Entry);
		}
	}

	if (ReplacedInBP > 0)
	{
		ModifiedBlueprints += 1;
		if (!bDryRun)
		{
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			FKismetEditorUtilities::CompileBlueprint(BP);
		}
	}
}

FJsonObject Report;
Report.SetBoolField("dryRun", bDryRun);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetNumberField("replacedNodeCount", ReplacedNodeCount);
Report.SetNumberField("failedPinRewires", FailedPinRewires);
Report.SetArrayField("migrations", MigrationLog);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} deprecated K2Node_CallFunction nodes across {} Blueprints ({} unmapped pin links).", ReplacedNodeCount, ModifiedBlueprints, FailedPinRewires);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
