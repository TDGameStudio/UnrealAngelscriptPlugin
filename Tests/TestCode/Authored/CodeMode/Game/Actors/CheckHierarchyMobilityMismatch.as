/**
 * @version v1
 * @summary Audits scene component hierarchies for mobility mismatches such as Static children attached under Movable parents or idle Movable props.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hierarchy-mobility-mismatch
 */
/**
 * @begin check-hierarchy-mobility-mismatch
 * @summary Compares parent-child EComponentMobility states across all actors and identifies idle Movable static mesh actors that never tick or simulate physics.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for component mobility audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 ParentChildMismatchCount = 0;
int32 IdleMovableMeshCount = 0;
FJsonArray Mismatches;
FJsonArray IdleMovableActors;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);

	for (int32 CompIdx = 0; CompIdx < SceneComps.Num(); ++CompIdx)
	{
		USceneComponent Child = SceneComps[CompIdx];
		if (Child == nullptr)
		{
			continue;
		}

		USceneComponent Parent = Child.GetAttachParent();
		if (Parent != nullptr && Parent.Mobility == EComponentMobility::Movable && Child.Mobility == EComponentMobility::Static)
		{
			ParentChildMismatchCount += 1;
			FJsonObject Mismatch;
			Mismatch.SetStringField("actor", Actor.GetActorNameOrLabel());
			Mismatch.SetStringField("parentComponent", FString::Format("{}", Parent.GetName()));
			Mismatch.SetStringField("childComponent", FString::Format("{}", Child.GetName()));
			Mismatches.AddObject(Mismatch);
		}
	}

	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(Actor);
	if (MeshActor != nullptr && !MeshActor.IsActorTickEnabled())
	{
		UStaticMeshComponent MeshComp = MeshActor.GetStaticMeshComponent();
		if (MeshComp != nullptr && MeshComp.Mobility == EComponentMobility::Movable && !MeshComp.IsSimulatingPhysics())
		{
			IdleMovableMeshCount += 1;
			FJsonObject IdleItem;
			IdleItem.SetStringField("actor", MeshActor.GetActorNameOrLabel());
			IdleItem.SetBoolField("visible", MeshComp.IsVisible());
			IdleMovableActors.AddObject(IdleItem);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("parentChildMobilityMismatches", ParentChildMismatchCount);
Report.SetNumberField("idleMovableStaticMeshActors", IdleMovableMeshCount);
Report.SetArrayField("mismatches", Mismatches);
Report.SetArrayField("idleMovableActors", IdleMovableActors);

UE_LOGFMT(LogAngelscript, Log, "Mobility audit: {} parent-child mismatches, {} idle Movable StaticMeshActors.", ParentChildMismatchCount, IdleMovableMeshCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
