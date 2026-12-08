/**
 * @version v1
 * @summary Evaluates every Blueprint MacroLibrary to classify macros as ready for FunctionLibrary migration or blocked by macro-only constructs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * analyze-macro-lib-to-func-lib-readiness
 */
/**
 * @begin analyze-macro-lib-to-func-lib-readiness
 * @summary Inspects MacroGraphs in BlueprintMacroLibrary assets for multi-exec outputs, wildcard pins, and latent calls to score BFL migration readiness.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 LibrariesScanned = 0;
int32 ReadyMacroCount = 0;
int32 BlockedMacroCount = 0;
FJsonArray MacroAssessments;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.BlueprintType != BPTYPE_MacroLibrary)
	{
		continue;
	}

	LibrariesScanned += 1;
	for (int32 MIdx = 0; MIdx < BP.MacroGraphs.Num(); ++MIdx)
	{
		UEdGraph MacroGraph = BP.MacroGraphs[MIdx];
		if (MacroGraph == nullptr)
		{
			continue;
		}

		int32 InputExecPins = 0;
		int32 OutputExecPins = 0;
		int32 WildcardPins = 0;
		int32 LatentNodes = 0;

		for (int32 NIdx = 0; NIdx < MacroGraph.Nodes.Num(); ++NIdx)
		{
			UK2Node_Tunnel TunnelNode = Cast<UK2Node_Tunnel>(MacroGraph.Nodes[NIdx]);
			if (TunnelNode != nullptr)
			{
				for (int32 PIdx = 0; PIdx < TunnelNode.Pins.Num(); ++PIdx)
				{
					UEdGraphPin Pin = TunnelNode.Pins[PIdx];
					if (Pin.PinType.PinCategory == FName("wildcard"))
					{
						WildcardPins += 1;
					}
					if (Pin.PinType.PinCategory == FName("exec"))
					{
						if (TunnelNode.bCanHaveOutputs)
						{
							InputExecPins += 1;
						}
						if (TunnelNode.bCanHaveInputs)
						{
							OutputExecPins += 1;
						}
					}
				}
			}

			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(MacroGraph.Nodes[NIdx]);
			if (CallNode != nullptr && CallNode.IsLatentFunction())
			{
				LatentNodes += 1;
			}
		}

		bool bReadyForBFL = (InputExecPins <= 1) && (OutputExecPins <= 1) && (WildcardPins == 0) && (LatentNodes == 0);
		if (bReadyForBFL)
		{
			ReadyMacroCount += 1;
		}
		else
		{
			BlockedMacroCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("library", Asset.PackageName.ToString());
		Item.SetStringField("macroName", MacroGraph.GetName());
		Item.SetBoolField("readyForBFL", bReadyForBFL);
		Item.SetNumberField("inputExecPins", InputExecPins);
		Item.SetNumberField("outputExecPins", OutputExecPins);
		Item.SetNumberField("wildcardPins", WildcardPins);
		Item.SetNumberField("latentNodes", LatentNodes);
		MacroAssessments.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("librariesScanned", LibrariesScanned);
Report.SetNumberField("readyForBFL", ReadyMacroCount);
Report.SetNumberField("blockedMacros", BlockedMacroCount);
Report.SetArrayField("macroAssessments", MacroAssessments);

UE_LOGFMT(LogAngelscript, Log, "MacroLibrary BFL readiness across {} libraries: {} ready to convert, {} blocked by macro-only features.", LibrariesScanned, ReadyMacroCount, BlockedMacroCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
