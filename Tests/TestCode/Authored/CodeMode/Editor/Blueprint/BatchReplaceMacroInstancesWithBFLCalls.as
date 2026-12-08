/**
 * @version v1
 * @summary Batch replaces UK2Node_MacroInstance nodes across consumer Blueprints with equivalent BlueprintFunctionLibrary call nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-replace-macro-instances-with-bfl-calls
 */
/**
 * @begin batch-replace-macro-instances-with-bfl-calls
 * @summary Finds consumers of a deprecated Blueprint MacroLibrary, swaps mapped UK2Node_MacroInstance nodes for BFL UK2Node_CallFunction nodes, and recompiles.
 * @topic CodeMode
 */
FName LegacyMacroLibPkg = FName("/Game/Core/Macros/ML_GameplayHelpers");
UClass TargetBFLClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.GameplayHelperFunctionLibrary");

TMap<FString, FString> MacroToBFLFunction;
MacroToBFLFunction.Add("IsActorAliveAndValid", "IsActorAliveAndValid");
MacroToBFLFunction.Add("ClampPercentZeroOne", "ClampNormalizedRatio");
MacroToBFLFunction.Add("FormatCooldownSeconds", "FormatCooldownText");

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

TArray<FName> ConsumerPackages;
IAssetRegistry::GetReferencers(LegacyMacroLibPkg, RefOptions, ConsumerPackages);

int32 ReplacedInstances = 0;
int32 ModifiedBlueprints = 0;
FJsonArray ConsumerResults;

for (int32 CIdx = 0; CIdx < ConsumerPackages.Num(); ++CIdx)
{
	TArray<FAssetData> PkgAssets;
	IAssetRegistry::GetAssetsByPackageName(ConsumerPackages[CIdx], PkgAssets);
	for (int32 AIdx = 0; AIdx < PkgAssets.Num(); ++AIdx)
	{
		UBlueprint BP = Cast<UBlueprint>(PkgAssets[AIdx].GetAsset());
		if (BP == nullptr || TargetBFLClass == nullptr)
		{
			continue;
		}

		TArray<UEdGraph> Graphs;
		BP.GetAllGraphs(Graphs);
		int32 ReplacedInBP = 0;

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

				FString MacroName = MacroNode.GetMacroGraph().GetName();
				FString BFLFuncName;
				if (!MacroToBFLFunction.Find(MacroName, BFLFuncName))
				{
					continue;
				}

				UFunction TargetFn = TargetBFLClass.FindFunctionByName(FName(BFLFuncName));
				if (TargetFn == nullptr)
				{
					continue;
				}

				BP.Modify();
				Graph.Modify();

				UK2Node_CallFunction BFLNode = NewObject<UK2Node_CallFunction>(Graph);
				BFLNode.SetFromFunction(TargetFn);
				BFLNode.NodePosX = MacroNode.NodePosX;
				BFLNode.NodePosY = MacroNode.NodePosY;
				Graph.AddNode(BFLNode, false, false);
				BFLNode.AllocateDefaultPins();

				for (int32 PIdx = 0; PIdx < MacroNode.Pins.Num(); ++PIdx)
				{
					UEdGraphPin OldPin = MacroNode.Pins[PIdx];
					UEdGraphPin NewPin = BFLNode.FindPin(OldPin.PinName);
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
				ReplacedInBP += 1;
				ReplacedInstances += 1;
			}
		}

		if (ReplacedInBP > 0)
		{
			ModifiedBlueprints += 1;
			FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
			FKismetEditorUtilities::CompileBlueprint(BP);

			FJsonObject Entry;
			Entry.SetStringField("consumerBlueprint", ConsumerPackages[CIdx].ToString());
			Entry.SetNumberField("replacedMacros", ReplacedInBP);
			ConsumerResults.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("legacyMacroLibrary", LegacyMacroLibPkg.ToString());
Report.SetNumberField("consumerPackagesScanned", ConsumerPackages.Num());
Report.SetNumberField("replacedInstances", ReplacedInstances);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("consumerResults", ConsumerResults);

UE_LOGFMT(LogAngelscript, Log, "Replaced {} macro instances with BFL calls across {} consumer Blueprints.", ReplacedInstances, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
