/**
 * @version v1
 * @summary Migrates legacy InputAction event nodes in PlayerController and Pawn Blueprints to Enhanced Input action event nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * migrate-depr-input-axis-nodes-to-enhanced-input
 */
/**
 * @begin migrate-depr-input-axis-nodes-to-enhanced-input
 * @summary Replaces legacy UK2Node_InputAction nodes with UK2Node_EnhancedInputAction mapped to UInputAction assets and reports unmapped actions.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

TMap<FString, FString> LegacyActionToAssetPath;
LegacyActionToAssetPath.Add("Jump", "/Game/Input/Actions/IA_Jump.IA_Jump");
LegacyActionToAssetPath.Add("Fire", "/Game/Input/Actions/IA_Fire.IA_Fire");
LegacyActionToAssetPath.Add("Interact", "/Game/Input/Actions/IA_Interact.IA_Interact");
LegacyActionToAssetPath.Add("Sprint", "/Game/Input/Actions/IA_Sprint.IA_Sprint");

int32 ConvertedNodes = 0;
int32 UnmappedCount = 0;
int32 ModifiedBlueprints = 0;
FJsonArray UnmappedActions;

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
	for (int32 GIdx = 0; GIdx < BP.UbergraphPages.Num(); ++GIdx)
	{
		UEdGraph Graph = BP.UbergraphPages[GIdx];
		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_InputAction LegacyNode = Cast<UK2Node_InputAction>(Nodes[NIdx]);
			if (LegacyNode == nullptr)
			{
				continue;
			}

			FString LegacyName = LegacyNode.InputActionName.ToString();
			FString InputActionPath;
			if (!LegacyActionToAssetPath.Find(LegacyName, InputActionPath))
			{
				UnmappedCount += 1;
				FJsonObject Miss;
				Miss.SetStringField("blueprint", Asset.PackageName.ToString());
				Miss.SetStringField("legacyActionName", LegacyName);
				UnmappedActions.AddObject(Miss);
				continue;
			}

			UInputAction TargetAction = Cast<UInputAction>(StaticLoadObject(UInputAction::StaticClass(), nullptr, InputActionPath));
			if (TargetAction == nullptr)
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UK2Node_EnhancedInputAction EnhancedNode = NewObject<UK2Node_EnhancedInputAction>(Graph);
			EnhancedNode.InputAction = TargetAction;
			EnhancedNode.NodePosX = LegacyNode.NodePosX;
			EnhancedNode.NodePosY = LegacyNode.NodePosY;
			Graph.AddNode(EnhancedNode, false, false);
			EnhancedNode.AllocateDefaultPins();

			UEdGraphPin OldPressed = LegacyNode.FindPin(FName("Pressed"));
			UEdGraphPin NewStarted = EnhancedNode.FindPin(FName("Started"));
			if (OldPressed != nullptr && NewStarted != nullptr)
			{
				for (int32 LIdx = 0; LIdx < OldPressed.LinkedTo.Num(); ++LIdx)
				{
					NewStarted.MakeLinkTo(OldPressed.LinkedTo[LIdx]);
				}
			}

			UEdGraphPin OldReleased = LegacyNode.FindPin(FName("Released"));
			UEdGraphPin NewCompleted = EnhancedNode.FindPin(FName("Completed"));
			if (OldReleased != nullptr && NewCompleted != nullptr)
			{
				for (int32 LIdx = 0; LIdx < OldReleased.LinkedTo.Num(); ++LIdx)
				{
					NewCompleted.MakeLinkTo(OldReleased.LinkedTo[LIdx]);
				}
			}

			LegacyNode.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, LegacyNode, true);
			bMutated = true;
			ConvertedNodes += 1;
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
Report.SetNumberField("convertedInputNodes", ConvertedNodes);
Report.SetNumberField("unmappedLegacyActions", UnmappedCount);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("unmappedDetails", UnmappedActions);

UE_LOGFMT(LogAngelscript, Log, "Converted {} legacy InputAction nodes to Enhanced Input across {} Blueprints ({} unmapped).", ConvertedNodes, ModifiedBlueprints, UnmappedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
