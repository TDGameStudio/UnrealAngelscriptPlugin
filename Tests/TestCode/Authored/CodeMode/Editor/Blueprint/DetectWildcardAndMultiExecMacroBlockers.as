/**
 * @version v1
 * @summary Deep-inspects MacroLibrary UK2Node_Tunnel pins to flag wildcard types, multi-exec branches, and latent blockers before BFL conversion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * detect-wildcard-and-multi-exec-macro-blockers
 */
/**
 * @begin detect-wildcard-and-multi-exec-macro-blockers
 * @summary Classifies macro conversion blockers such as CustomThunk wildcard pins, ExpandEnumAsExecs branches, and latent nodes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Core/Macros"), Assets, true);

int32 WildcardBlockerMacros = 0;
int32 MultiExecBlockerMacros = 0;
int32 LatentBlockerMacros = 0;
FJsonArray BlockerDetails;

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

	for (int32 MIdx = 0; MIdx < BP.MacroGraphs.Num(); ++MIdx)
	{
		UEdGraph MacroGraph = BP.MacroGraphs[MIdx];
		if (MacroGraph == nullptr)
		{
			continue;
		}

		FJsonArray WildcardPinNames;
		int32 OutExecCount = 0;
		bool bHasLatent = false;

		for (int32 NIdx = 0; NIdx < MacroGraph.Nodes.Num(); ++NIdx)
		{
			UK2Node_Tunnel Tunnel = Cast<UK2Node_Tunnel>(MacroGraph.Nodes[NIdx]);
			if (Tunnel != nullptr)
			{
				for (int32 PIdx = 0; PIdx < Tunnel.Pins.Num(); ++PIdx)
				{
					UEdGraphPin Pin = Tunnel.Pins[PIdx];
					if (Pin.PinType.PinCategory == FName("wildcard"))
					{
						WildcardPinNames.AddString(Pin.PinName.ToString());
					}
					if (Tunnel.bCanHaveInputs && Pin.PinType.PinCategory == FName("exec"))
					{
						OutExecCount += 1;
					}
				}
			}

			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(MacroGraph.Nodes[NIdx]);
			if (CallNode != nullptr && CallNode.IsLatentFunction())
			{
				bHasLatent = true;
			}
		}

		bool bHasWildcard = WildcardPinNames.Num() > 0;
		bool bHasMultiExec = OutExecCount > 1;
		if (!bHasWildcard && !bHasMultiExec && !bHasLatent)
		{
			continue;
		}

		if (bHasWildcard)
		{
			WildcardBlockerMacros += 1;
		}
		if (bHasMultiExec)
		{
			MultiExecBlockerMacros += 1;
		}
		if (bHasLatent)
		{
			LatentBlockerMacros += 1;
		}

		FJsonObject Blocker;
		Blocker.SetStringField("library", Asset.PackageName.ToString());
		Blocker.SetStringField("macroName", MacroGraph.GetName());
		Blocker.SetArrayField("wildcardPins", WildcardPinNames);
		Blocker.SetNumberField("outputExecBranches", OutExecCount);
		Blocker.SetBoolField("usesLatentNodes", bHasLatent);
		Blocker.SetStringField("recommendedStrategy", bHasWildcard ? "CustomThunkOrASOverload" : (bHasMultiExec ? "ExpandEnumAsExecs" : "AsyncActionProxy"));
		BlockerDetails.AddObject(Blocker);
	}
}

FJsonObject Report;
Report.SetNumberField("wildcardBlockerMacros", WildcardBlockerMacros);
Report.SetNumberField("multiExecBlockerMacros", MultiExecBlockerMacros);
Report.SetNumberField("latentBlockerMacros", LatentBlockerMacros);
Report.SetArrayField("blockers", BlockerDetails);

UE_LOGFMT(LogAngelscript, Log, "Detected macro BFL blockers: {} wildcard, {} multi-exec, {} latent.", WildcardBlockerMacros, MultiExecBlockerMacros, LatentBlockerMacros);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
