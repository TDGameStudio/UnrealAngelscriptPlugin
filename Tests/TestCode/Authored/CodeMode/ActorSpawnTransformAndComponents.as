/**
 * @version v1
 * @summary Spawning actors, mutating USceneComponent relative transform and visibility, scaling actors, enumerating components, and cleaning up with DestroyActor.
 * @topic CodeMode
 * @topic CodeModeGame
 *
 * spawn-mutate-and-destroy-actor
 * inspect-and-toggle-scene-components
 */
/**
 * @begin spawn-mutate-and-destroy-actor
 * @summary Statements snippet spawning an AActor, scaling it, enumerating its USceneComponents, and destroying it cleanly.
 * @topic CodeMode
 */
FVector SpawnLocation(150.0, -75.0, 25.0);
AActor Spawned = SpawnActor(AActor::StaticClass(), SpawnLocation, FRotator::ZeroRotator);
if (Spawned == nullptr)
{
	Throw("SpawnActor returned nullptr for AActor::StaticClass().");
}

Spawned.SetActorScale3D(FVector(2.0, 2.0, 2.0));

TArray<USceneComponent> SceneComponents;
Spawned.GetComponentsByClass(SceneComponents);
for (int32 Index = 0; Index < SceneComponents.Num(); ++Index)
{
	USceneComponent Comp = SceneComponents[Index];
	if (Comp != nullptr)
	{
		Comp.SetRelativeLocation(FVector(10.0, 20.0, 30.0));
		Comp.SetRelativeRotation(FRotator(0.0, 45.0, 0.0));
		Comp.SetVisibility(false, true);
	}
}

FString SpawnedLabel = FString::Format("{}", Spawned.GetName());
int32 ComponentCount = SceneComponents.Num();
Spawned.DestroyActor();

UE_LOGFMT(LogAngelscript, Log, "Spawned and destroyed transient test actor {}.", SpawnedLabel);
CodeMode::SetResultJson("{" + FString::Format("\"spawnedLabel\":\"{}\",\"sceneComponentCount\":{},\"destroyed\":true", SpawnedLabel, ComponentCount) + "}");
/** @end */
/**
 * @begin inspect-and-toggle-scene-components
 * @summary Statements snippet scanning existing actors in the current world, adjusting USceneComponent transform/visibility on tagged actors, and reporting counts.
 * @topic CodeMode
 */
TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(FName("CodeModeMutable"), TaggedActors);

int32 MutatedComponents = 0;
for (int32 ActorIndex = 0; ActorIndex < TaggedActors.Num(); ++ActorIndex)
{
	AActor Target = TaggedActors[ActorIndex];
	if (Target == nullptr)
	{
		continue;
	}

	Target.SetActorScale3D(FVector(1.5, 1.5, 1.5));

	TArray<USceneComponent> Components;
	Target.GetComponentsByClass(Components);
	for (int32 CompIndex = 0; CompIndex < Components.Num(); ++CompIndex)
	{
		USceneComponent SceneComp = Components[CompIndex];
		if (SceneComp == nullptr)
		{
			continue;
		}

		SceneComp.SetRelativeLocation(FVector(0.0, 0.0, 50.0));
		SceneComp.SetRelativeRotation(FRotator(0.0, 90.0, 0.0));
		SceneComp.SetVisibility(true, false);
		MutatedComponents += 1;
	}
}

UE_LOGFMT(LogAngelscript, Log, "Updated {} scene components across {} actors.", MutatedComponents, TaggedActors.Num());
CodeMode::SetResultJson("{" + FString::Format("\"mutatedActorCount\":{},\"mutatedComponentCount\":{}", TaggedActors.Num(), MutatedComponents) + "}");
/** @end */
