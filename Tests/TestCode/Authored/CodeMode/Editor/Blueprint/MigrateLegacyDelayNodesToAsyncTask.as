/**
 * @version v1
 * @summary Migrates legacy Kismet Delay nodes in Gameplay Ability Blueprints to cancellable async timer task nodes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * migrate-legacy-delay-nodes-to-async-task
 */
/**
 * @begin migrate-legacy-delay-nodes-to-async-task
 * @summary Replaces Kismet Delay calls in ability Blueprints with WaitDelay async task nodes, remapping Duration and Completed pins.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Abilities"), Assets, true);

UClass WaitDelayTaskClass = FindObject<UClass>(nullptr, "/Script/GameplayAbilities.AbilityTask_WaitDelay");
UFunction FactoryFunc = WaitDelayTaskClass != nullptr ? WaitDelayTaskClass.FindFunctionByName(FName("WaitDelay")) : nullptr;

int32 ScannedBlueprints = 0;
int32 MigratedNodes = 0;
int32 RetriggerableSkipped = 0;
FJsonArray MigratedRecords;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || FactoryFunc == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	bool bBlueprintMutated = false;

	for (int32 GIdx = 0; GIdx < BP.UbergraphPages.Num(); ++GIdx)
	{
		UEdGraph Graph = BP.UbergraphPages[GIdx];
		if (Graph == nullptr)
		{
			continue;
		}

		TArray<UEdGraphNode> Nodes = Graph.Nodes;
		for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
		{
			UK2Node_CallFunction CallNode = Cast<UK2Node_CallFunction>(Nodes[NIdx]);
			if (CallNode == nullptr)
			{
				continue;
			}

			FName FuncName = CallNode.FunctionReference.GetMemberName();
			if (FuncName == FName("RetriggerableDelay"))
			{
				RetriggerableSkipped += 1;
				continue;
			}
			if (FuncName != FName("Delay"))
			{
				continue;
			}

			BP.Modify();
			Graph.Modify();

			UK2Node_BaseAsyncTask AsyncNode = NewObject<UK2Node_BaseAsyncTask>(Graph);
			AsyncNode.ProxyFactoryFunctionName = FName("WaitDelay");
			AsyncNode.ProxyFactoryClass = WaitDelayTaskClass;
			AsyncNode.ProxyClass = WaitDelayTaskClass;
			AsyncNode.NodePosX = CallNode.NodePosX;
			AsyncNode.NodePosY = CallNode.NodePosY;
			Graph.AddNode(AsyncNode, false, false);
			AsyncNode.AllocateDefaultPins();

			UEdGraphPin OldExecIn = CallNode.FindPin(FName("execute"));
			UEdGraphPin NewExecIn = AsyncNode.FindPin(FName("execute"));
			if (OldExecIn != nullptr && NewExecIn != nullptr)
			{
				for (int32 LIdx = 0; LIdx < OldExecIn.LinkedTo.Num(); ++LIdx)
				{
					NewExecIn.MakeLinkTo(OldExecIn.LinkedTo[LIdx]);
				}
			}

			UEdGraphPin OldDuration = CallNode.FindPin(FName("Duration"));
			UEdGraphPin NewTime = AsyncNode.FindPin(FName("Time"));
			if (OldDuration != nullptr && NewTime != nullptr)
			{
				if (OldDuration.LinkedTo.Num() > 0)
				{
					NewTime.MakeLinkTo(OldDuration.LinkedTo[0]);
				}
				else
				{
					NewTime.DefaultValue = OldDuration.DefaultValue;
				}
			}

			UEdGraphPin OldCompleted = CallNode.FindPin(FName("Completed"));
			UEdGraphPin NewOnFinish = AsyncNode.FindPin(FName("OnFinish"));
			if (OldCompleted != nullptr && NewOnFinish != nullptr)
			{
				for (int32 LIdx = 0; LIdx < OldCompleted.LinkedTo.Num(); ++LIdx)
				{
					NewOnFinish.MakeLinkTo(OldCompleted.LinkedTo[LIdx]);
				}
			}

			CallNode.BreakAllNodeLinks();
			FBlueprintEditorUtils::RemoveNode(BP, CallNode, true);
			bBlueprintMutated = true;
			MigratedNodes += 1;

			FJsonObject Record;
			Record.SetStringField("blueprint", Asset.PackageName.ToString());
			Record.SetStringField("graph", Graph.GetName());
			Record.SetNumberField("posX", AsyncNode.NodePosX);
			MigratedRecords.AddObject(Record);
		}
	}

	if (bBlueprintMutated)
	{
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		FKismetEditorUtilities::CompileBlueprint(BP);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedBlueprints", ScannedBlueprints);
Report.SetNumberField("migratedDelayNodes", MigratedNodes);
Report.SetNumberField("retriggerableDelaysSkipped", RetriggerableSkipped);
Report.SetArrayField("migratedRecords", MigratedRecords);

UE_LOGFMT(LogAngelscript, Log, "Migrated {} Delay nodes to WaitDelay async tasks across {} ability Blueprints ({} retriggerable skipped).", MigratedNodes, ScannedBlueprints, RetriggerableSkipped);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
