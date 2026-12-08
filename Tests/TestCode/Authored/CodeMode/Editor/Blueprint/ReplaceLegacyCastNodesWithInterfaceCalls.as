/**
 * @version v1
 * @summary Converts heavy UK2Node_DynamicCast chains into decoupled Blueprint interface message calls to eliminate hard asset references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * replace-legacy-cast-nodes-with-interface-calls
 */
/**
 * @begin replace-legacy-cast-nodes-with-interface-calls
 * @summary Detects dynamic casts to heavy character Blueprints followed by a single function call and rewrites them into interface message calls.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), Assets, true);

UClass TargetInterfaceClass = FindObject<UClass>(nullptr, "/Script/AngelscriptCode.DamageableInterface");
TSet<FString> HeavyLegacyCastTargets;
HeavyLegacyCastTargets.Add("BP_PlayerCharacter_C");
HeavyLegacyCastTargets.Add("BP_BossCharacter_C");

int32 CastsReplaced = 0;
int32 CastsDeferredMultiUse = 0;
int32 ModifiedBlueprints = 0;
FJsonArray RewrittenSites;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || TargetInterfaceClass == nullptr)
	{
		continue;
	}

	TArray<UEdGraph> Graphs;
	BP.GetAllGraphs(Graphs);
	bool bChanged = false;

	for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
	{
		UEdGraph Graph = Graphs[GIdx];
		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_DynamicCast CastNode = Cast<UK2Node_DynamicCast>(Nodes[NIdx]);
			if (CastNode == nullptr || CastNode.TargetType == nullptr)
			{
				continue;
			}

			if (!HeavyLegacyCastTargets.Contains(CastNode.TargetType.GetName()))
			{
				continue;
			}

			UEdGraphPin CastResultPin = CastNode.GetCastResultPin();
			if (CastResultPin == nullptr || CastResultPin.LinkedTo.Num() != 1)
			{
				CastsDeferredMultiUse += 1;
				continue;
			}

			UK2Node_CallFunction DownstreamCall = Cast<UK2Node_CallFunction>(CastResultPin.LinkedTo[0].GetOwningNode());
			if (DownstreamCall == nullptr)
			{
				CastsDeferredMultiUse += 1;
				continue;
			}

			FName FuncName = DownstreamCall.FunctionReference.GetMemberName();
			UFunction InterfaceFunc = TargetInterfaceClass.FindFunctionByName(FuncName);
			if (InterfaceFunc == nullptr)
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UEdGraphPin ObjectInPin = CastNode.GetCastSourcePin();
			UEdGraphPin CastExecIn = CastNode.GetExecPin();
			UEdGraphPin CallSelfPin = DownstreamCall.FindPin(FName("self"));
			UEdGraphPin CallExecIn = DownstreamCall.FindPin(FName("execute"));

			DownstreamCall.SetFromFunction(InterfaceFunc);
			DownstreamCall.bIsInterfaceCall = true;
			DownstreamCall.ReconstructNode();

			if (ObjectInPin != nullptr && CallSelfPin != nullptr && ObjectInPin.LinkedTo.Num() > 0)
			{
				CallSelfPin.BreakAllPinLinks();
				CallSelfPin.MakeLinkTo(ObjectInPin.LinkedTo[0]);
			}

			if (CastExecIn != nullptr && CallExecIn != nullptr)
			{
				CallExecIn.BreakAllPinLinks();
				for (int32 EIdx = 0; EIdx < CastExecIn.LinkedTo.Num(); ++EIdx)
				{
					CallExecIn.MakeLinkTo(CastExecIn.LinkedTo[EIdx]);
				}
			}

			CastNode.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, CastNode, true);
			bChanged = true;
			CastsReplaced += 1;

			FJsonObject Site;
			Site.SetStringField("blueprint", Asset.PackageName.ToString());
			Site.SetStringField("removedCastTarget", CastNode.TargetType.GetName());
			Site.SetStringField("interfaceMethod", FuncName.ToString());
			RewrittenSites.AddObject(Site);
		}
	}

	if (bChanged)
	{
		ModifiedBlueprints += 1;
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);
	}
}

FJsonObject Report;
Report.SetNumberField("castsReplaced", CastsReplaced);
Report.SetNumberField("castsDeferredMultiUse", CastsDeferredMultiUse);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("rewrittenSites", RewrittenSites);

UE_LOGFMT(LogAngelscript, Log, "Converted {} heavy DynamicCast chains to interface calls across {} Blueprints ({} multi-use casts left for manual review).", CastsReplaced, ModifiedBlueprints, CastsDeferredMultiUse);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
