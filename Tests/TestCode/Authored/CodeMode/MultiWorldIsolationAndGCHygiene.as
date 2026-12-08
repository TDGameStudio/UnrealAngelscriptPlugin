/**
 * @version v1
 * @summary Multi-world isolation verification and repeated-evaluation garbage collection hygiene without lingering UObject references.
 * @topic CodeMode
 * @topic CodeModeGame
 *
 * multiworld-identity-and-actor-count
 * multiworld-spawn-scoped-actor
 * repeated-eval-gc-hygiene-pass
 */
/**
 * @begin multiworld-identity-and-actor-count
 * @summary Statements snippet reporting the currently bound UWorld identity and actor count to prove isolated multi-world routing.
 * @topic CodeMode
 */
UWorld ActiveWorld = GetCurrentWorld();
if (ActiveWorld == nullptr)
{
	Throw("GetCurrentWorld returned nullptr.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

UE_LOGFMT(LogAngelscript, Log, "Bound world={} actors={}.", ActiveWorld.GetName(), Actors.Num());
CodeMode::SetResultJson("{" + FString::Format("\"worldName\":\"{}\",\"actorCount\":{}", ActiveWorld.GetName(), Actors.Num()) + "}");
/** @end */
/**
 * @begin multiworld-spawn-scoped-actor
 * @summary Statements snippet spawning an actor into the explicitly bound world and verifying it belongs to GetCurrentWorld().
 * @topic CodeMode
 */
UWorld ActiveWorld = GetCurrentWorld();
if (ActiveWorld == nullptr)
{
	Throw("GetCurrentWorld returned nullptr before spawn.");
}

AActor ScopedActor = SpawnActor(AActor::StaticClass(), FVector(50.0, 0.0, 0.0), FRotator::ZeroRotator);
if (ScopedActor == nullptr)
{
	Throw("Failed to spawn scoped actor in bound world.");
}

UWorld ActorWorld = ScopedActor.GetWorld();
bool bMatchesBoundWorld = (ActorWorld == ActiveWorld);

UE_LOGFMT(LogAngelscript, Log, "Spawned {} in world {}.", ScopedActor.GetName(), ActiveWorld.GetName());
CodeMode::SetResultJson("{" + FString::Format("\"worldName\":\"{}\",\"actorName\":\"{}\",\"matchesBoundWorld\":{}", ActiveWorld.GetName(), ScopedActor.GetName(), bMatchesBoundWorld) + "}");
/** @end */
/**
 * @begin repeated-eval-gc-hygiene-pass
 * @summary Statements snippet allocating temporary transient UObjects and local containers that must become fully collectible after module teardown.
 * @topic CodeMode
 */
UWorld ActiveWorld = GetCurrentWorld();
TArray<UObject> ScratchObjects;
for (int32 Index = 0; Index < 4; ++Index)
{
	UObject Scratch = NewObject(GetTransientPackage(), UDataTable::StaticClass(), NAME_None, true);
	if (Scratch != nullptr)
	{
		ScratchObjects.Add(Scratch);
	}
}

CodeMode::SetResultJson("{" + FString::Format("\"hasWorld\":{},\"allocatedScratchCount\":{}", ActiveWorld != nullptr, ScratchObjects.Num()) + "}");
/** @end */
