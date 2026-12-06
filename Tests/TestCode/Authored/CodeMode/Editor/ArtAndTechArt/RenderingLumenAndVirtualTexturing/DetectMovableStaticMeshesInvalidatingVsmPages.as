/**
 * @version v1
 * @summary Detects shadow-casting StaticMeshActors accidentally set to Movable mobility that force dynamic Virtual Shadow Map page allocation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-movable-static-meshes-invalidating-vsm-pages
 */
/**
 * @begin detect-movable-static-meshes-invalidating-vsm-pages
 * @summary Finds Movable AStaticMeshActors with CastShadow enabled that lack physics simulation, actor ticking, and dynamic attachment parents.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray AccidentalMovables;
int32 TotalMovableMeshes = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || !MeshComp.CastShadow)
	{
		continue;
	}

	if (MeshComp.Mobility != EComponentMobility::Movable)
	{
		continue;
	}

	TotalMovableMeshes += 1;
	bool bSimulatesPhysics = MeshComp.IsSimulatingPhysics();
	bool bTicks = Actor.IsActorTickEnabled();
	bool bHasAttachParent = MeshComp.GetAttachParent() != nullptr;
	bool bExplicitDynamicTag = Actor.ActorHasTag(n"DynamicProp") || Actor.ActorHasTag(n"SequencerAnimated");

	if (!bSimulatesPhysics && !bTicks && !bHasAttachParent && !bExplicitDynamicTag)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("boundsRadiusCm", MeshComp.Bounds.SphereRadius);
		Entry.SetStringField("issue", "Shadow-casting Movable mesh has no physics, tick, or parent attachment; forces dynamic VSM cache.");
		AccidentalMovables.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalMovableShadowMeshes", TotalMovableMeshes);
Report.SetNumberField("accidentalMovableCount", AccidentalMovables.Num());
Report.SetArrayField("accidentalMovables", AccidentalMovables);

if (AccidentalMovables.Num() > 0)
{
	Warning(f"Detected {AccidentalMovables.Num()} likely static meshes left as Movable, preventing VSM static page caching.");
}
else
{
	Log(f"All {TotalMovableMeshes} Movable shadow-casting static meshes have justified dynamic behavior.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
