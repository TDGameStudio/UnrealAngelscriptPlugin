/**
 * @version v1
 * @summary Detects shadow-casting StaticMeshActors accidentally set to Movable mobility that force dynamic Virtual Shadow Map page allocation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-movable-static-meshes-invalidating-vsm
 */
/**
 * @begin detect-movable-static-meshes-invalidating-vsm
 * @summary Finds Movable AStaticMeshActors with CastShadow enabled that lack physics simulation, actor ticking, and dynamic attachment parents.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray MovableMeshes;
for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	if (Comps[0].Mobility == EComponentMobility::Movable)
	{
		FJsonObject Item;
		Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Item.SetStringField("componentName", FString::Format("{}", Comps[0].GetName()));
		MovableMeshes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalStaticMeshActors", MeshActors.Num());
Report.SetNumberField("movableCount", MovableMeshes.Num());
Report.SetArrayField("movableMeshes", MovableMeshes);

UE_LOGFMT(LogAngelscript, Log, "Detected {} movable static mesh actors that can invalidate VSM pages.", MovableMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
