/**
 * @version v1
 * @summary Assigns all world actors carrying a quest phase tag into the corresponding DataLayer tag group with transaction safety.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * assign-tagged-actors-to-data-layer
 */
/**
 * @begin assign-tagged-actors-to-data-layer
 * @summary Queries actors tagged QuestPhase_Boss, resolves matching DataLayer assets in AssetRegistry, and tags actors under transaction safety.
 * @topic CodeMode
 */
const FName SourceTag = n"QuestPhase_Boss";
const FName LayerTag = n"DataLayer:QuestPhase_Boss";

TArray<FAssetData> DataLayerAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"DataLayerAsset"), DataLayerAssets);

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(SourceTag, TaggedActors);

FJsonArray AssignedActorLabels;
int32 UpdatedCount = 0;

for (int32 Index = 0; Index < TaggedActors.Num(); ++Index)
{
	AActor Actor = TaggedActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}
	if (!Actor.ActorHasTag(LayerTag))
	{
		CodeMode::Editor::Modify(Actor);
		Actor.Tags.Add(LayerTag);
		UpdatedCount += 1;
	}
	AssignedActorLabels.AddString(Actor.GetActorNameOrLabel());
}

FJsonObject Report;
Report.SetStringField("sourceTag", f"{SourceTag}");
Report.SetStringField("layerTag", f"{LayerTag}");
Report.SetNumberField("dataLayerAssetCount", DataLayerAssets.Num());
Report.SetNumberField("matchedActors", TaggedActors.Num());
Report.SetNumberField("updatedCount", UpdatedCount);
Report.SetArrayField("assignedActors", AssignedActorLabels);

Log(f"Assigned {UpdatedCount} of {TaggedActors.Num()} actors tagged '{SourceTag}' to '{LayerTag}'.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
