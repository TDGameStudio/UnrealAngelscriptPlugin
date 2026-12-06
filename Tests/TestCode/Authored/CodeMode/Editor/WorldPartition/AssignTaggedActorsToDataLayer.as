/**
 * @version v1
 * @summary Assigns all world actors carrying a quest phase tag into the corresponding DataLayer instance with transaction safety.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * assign-tagged-actors-to-data-layer
 */
/**
 * @begin assign-tagged-actors-to-data-layer
 * @summary Queries actors tagged QuestPhase_Boss, resolves the matching DataLayer instance, and calls UDataLayerEditorSubsystem::AddActorsToDataLayer after Modify().
 * @topic CodeMode
 */
UDataLayerEditorSubsystem DataLayerSub = UDataLayerEditorSubsystem::Get();
if (DataLayerSub == nullptr)
{
	Throw("UDataLayerEditorSubsystem is unavailable.");
}

const FName SourceTag = n"QuestPhase_Boss";
const FString TargetLayerName = "QuestPhase_Boss";

UDataLayerInstance TargetLayer = nullptr;
TArray<UDataLayerInstance> AllLayers = DataLayerSub.GetAllDataLayers();
for (int32 Index = 0; Index < AllLayers.Num(); ++Index)
{
	UDataLayerInstance Candidate = AllLayers[Index];
	if (Candidate != nullptr && Candidate.GetDataLayerShortName() == TargetLayerName)
	{
		TargetLayer = Candidate;
		break;
	}
}

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(SourceTag, TaggedActors);

FJsonArray AssignedActorLabels;
bool bAssignedOk = false;

if (TargetLayer != nullptr && TaggedActors.Num() > 0)
{
	for (int32 Index = 0; Index < TaggedActors.Num(); ++Index)
	{
		AActor Actor = TaggedActors[Index];
		if (Actor != nullptr)
		{
			Actor.Modify();
			AssignedActorLabels.AddString(Actor.GetActorNameOrLabel());
		}
	}

	bAssignedOk = DataLayerSub.AddActorsToDataLayer(TaggedActors, TargetLayer);
}
else if (TargetLayer == nullptr)
{
	Warning(f"Target DataLayer '{TargetLayerName}' was not found in the current world.");
}

FJsonObject Report;
Report.SetStringField("sourceTag", f"{SourceTag}");
Report.SetStringField("targetLayerName", TargetLayerName);
Report.SetBoolField("targetLayerFound", TargetLayer != nullptr);
Report.SetNumberField("matchedActors", TaggedActors.Num());
Report.SetBoolField("assignedSucceeded", bAssignedOk);
Report.SetArrayField("assignedActors", AssignedActorLabels);

Log(f"Assigned {TaggedActors.Num()} actors tagged '{SourceTag}' to DataLayer '{TargetLayerName}' (success={bAssignedOk}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
