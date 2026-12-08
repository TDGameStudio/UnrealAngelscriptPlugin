/**
 * @version v1
 * @summary Batch removes unused Blueprint Timeline templates whose UK2Node_Timeline nodes are missing or completely unwired.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * batch-collapse-unused-timeline-components
 */
/**
 * @begin batch-collapse-unused-timeline-components
 * @summary Audits UBlueprint Timelines for orphaned or unwired UK2Node_Timeline entries and strips them via FBlueprintEditorUtils RemoveTimeline.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 RemovedTimelines = 0;
int32 ModifiedBlueprints = 0;
FJsonArray TimelineRemovals;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.Timelines.Num() == 0)
	{
		continue;
	}

	TSet<FName> ActiveTimelineNames;
	for (int32 GIdx = 0; GIdx < BP.UbergraphPages.Num(); ++GIdx)
	{
		UEdGraph Graph = BP.UbergraphPages[GIdx];
		for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
		{
			UK2Node_Timeline TimelineNode = Cast<UK2Node_Timeline>(Graph.Nodes[NIdx]);
			if (TimelineNode == nullptr)
			{
				continue;
			}

			bool bAnyPinWired = false;
			for (int32 PIdx = 0; PIdx < TimelineNode.Pins.Num(); ++PIdx)
			{
				if (TimelineNode.Pins[PIdx].LinkedTo.Num() > 0)
				{
					bAnyPinWired = true;
					break;
				}
			}

			if (bAnyPinWired)
			{
				ActiveTimelineNames.Add(TimelineNode.TimelineName);
			}
		}
	}

	TArray<UTimelineTemplate> DeadTimelines;
	for (int32 TIdx = 0; TIdx < BP.Timelines.Num(); ++TIdx)
	{
		UTimelineTemplate Template = BP.Timelines[TIdx];
		if (Template != nullptr && !ActiveTimelineNames.Contains(Template.GetFName()))
		{
			DeadTimelines.Add(Template);
		}
	}

	if (DeadTimelines.Num() == 0)
	{
		continue;
	}

	BP.Modify();
	for (int32 DIdx = 0; DIdx < DeadTimelines.Num(); ++DIdx)
	{
		FString NameStr = DeadTimelines[DIdx].GetName();
		FBlueprintEditorUtils::RemoveTimeline(BP, DeadTimelines[DIdx], true);
		RemovedTimelines += 1;

		FJsonObject Item;
		Item.SetStringField("blueprint", Asset.PackageName.ToString());
		Item.SetStringField("removedTimeline", NameStr);
		TimelineRemovals.AddObject(Item);
	}

	ModifiedBlueprints += 1;
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	FKismetEditorUtilities::CompileBlueprint(BP);
}

FJsonObject Report;
Report.SetNumberField("removedTimelines", RemovedTimelines);
Report.SetNumberField("modifiedBlueprints", ModifiedBlueprints);
Report.SetArrayField("timelineRemovals", TimelineRemovals);

UE_LOGFMT(LogAngelscript, Log, "Removed {} unused Timeline templates across {} Blueprints.", RemovedTimelines, ModifiedBlueprints);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
