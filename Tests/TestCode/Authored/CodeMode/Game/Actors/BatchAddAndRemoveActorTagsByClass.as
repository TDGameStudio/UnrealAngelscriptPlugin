/**
 * @version v1
 * @summary Batch-updates actor tags on all static mesh actors by adding a standardized audit tag and removing deprecated legacy tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-add-and-remove-actor-tags-by-class
 */
/**
 * @begin batch-add-and-remove-actor-tags-by-class
 * @summary Iterates all AStaticMeshActor instances, removes LegacyStaticProp tags, ensures EnvStaticAudited is present, and records tag deltas.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FName StandardTag = FName("EnvStaticAudited");
FName DeprecatedTag = FName("LegacyStaticProp");

int32 AddedCount = 0;
int32 RemovedCount = 0;
int32 TouchedActors = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	bool bModified = false;
	if (MeshActor.Tags.Contains(DeprecatedTag))
	{
		MeshActor.Modify();
		MeshActor.Tags.Remove(DeprecatedTag);
		RemovedCount += 1;
		bModified = true;
	}

	if (!MeshActor.Tags.Contains(StandardTag))
	{
		if (!bModified)
		{
			MeshActor.Modify();
		}
		MeshActor.Tags.Add(StandardTag);
		AddedCount += 1;
		bModified = true;
	}

	if (bModified)
	{
		TouchedActors += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("staticMeshActorCount", MeshActors.Num());
Report.SetNumberField("touchedActors", TouchedActors);
Report.SetNumberField("standardTagsAdded", AddedCount);
Report.SetNumberField("deprecatedTagsRemoved", RemovedCount);
Report.SetStringField("addedTag", FString::Format("{}", StandardTag));
Report.SetStringField("removedTag", FString::Format("{}", DeprecatedTag));

UE_LOGFMT(LogAngelscript, Log, "Updated tags on {}/{} static mesh actors (+{} {}, -{} {}).", TouchedActors, MeshActors.Num(), AddedCount, StandardTag, RemovedCount, DeprecatedTag);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
