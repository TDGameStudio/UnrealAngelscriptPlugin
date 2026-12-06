/**
 * @version v1
 * @summary Batch-assigns a safe WorldPositionOffsetDisableDistance on shadow-casting environment meshes to curb Virtual Shadow Map page invalidations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * fix-vsm-wpo-disable-distance-on-environment-props
 */
/**
 * @begin fix-vsm-wpo-disable-distance-on-environment-props
 * @summary Sets WorldPositionOffsetDisableDistance to 3500 cm on tagged foliage or WPO static mesh components currently set to zero.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

int32 TargetDisableDistanceCm = 3500;
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray UpdatedActors;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || !MeshComp.CastShadow)
	{
		continue;
	}

	if (!MeshComp.bEvaluateWorldPositionOffset && !Actor.ActorHasTag(n"WPO") && !Actor.ActorHasTag(n"Foliage"))
	{
		continue;
	}

	InspectedCount += 1;
	if (MeshComp.WorldPositionOffsetDisableDistance <= 0)
	{
		MeshComp.Modify();
		MeshComp.WorldPositionOffsetDisableDistance = TargetDisableDistanceCm;

		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("previousDistanceCm", 0);
		Entry.SetNumberField("appliedDistanceCm", TargetDisableDistanceCm);
		UpdatedActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedWpoActors", InspectedCount);
Report.SetNumberField("targetDisableDistanceCm", TargetDisableDistanceCm);
Report.SetNumberField("updatedActorCount", UpdatedActors.Num());
Report.SetArrayField("updatedActors", UpdatedActors);

Log(f"Configured WorldPositionOffsetDisableDistance={TargetDisableDistanceCm} on {UpdatedActors.Num()} of {InspectedCount} WPO environment actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
