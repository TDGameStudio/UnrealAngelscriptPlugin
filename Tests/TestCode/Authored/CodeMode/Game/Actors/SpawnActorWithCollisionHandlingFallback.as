/**
 * @version v1
 * @summary Spawns an actor using FActorSpawnParameters with collision adjustment fallback and measures spawn displacement.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-actor-with-collision-handling-fallback
 */
/**
 * @begin spawn-actor-with-collision-handling-fallback
 * @summary Configures FActorSpawnParameters with AdjustIfPossibleButAlwaysSpawn and compares requested versus resolved world coordinates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for collision-aware spawn test.");
}

FVector RequestedLocation(0.0, 0.0, 50.0);
FRotator RequestedRotation(0.0, 90.0, 0.0);

FActorSpawnParameters SpawnParams;
SpawnParams.SetSpawnCollisionHandlingOverride(ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
SpawnParams.SetbNoFail(true);

FTransform SpawnTransform(RequestedRotation, RequestedLocation);
AActor Spawned = SpawnActor(AActor::StaticClass(), SpawnTransform, SpawnParams);
if (Spawned == nullptr)
{
	Throw("Actor::SpawnActor failed even with bNoFail and AdjustIfPossibleButAlwaysSpawn.");
}

FVector ResolvedLocation = Spawned.GetActorLocation();
float64 DisplacementCm = (RequestedLocation).Distance(ResolvedLocation);
bool bWasAdjusted = DisplacementCm > 0.1;
FString ActorLabel = Spawned.GetActorNameOrLabel();

Spawned.DestroyActor();

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetStringField("actor", ActorLabel);
Report.SetNumberField("requestedX", RequestedLocation.X);
Report.SetNumberField("requestedY", RequestedLocation.Y);
Report.SetNumberField("requestedZ", RequestedLocation.Z);
Report.SetNumberField("resolvedX", ResolvedLocation.X);
Report.SetNumberField("resolvedY", ResolvedLocation.Y);
Report.SetNumberField("resolvedZ", ResolvedLocation.Z);
Report.SetNumberField("displacementCm", DisplacementCm);
Report.SetBoolField("wasAdjusted", bWasAdjusted);
Report.SetBoolField("cleanedUp", true);

UE_LOGFMT(LogAngelscript, Log, "Spawned {} with displacement {} cm (adjusted={}) and cleaned up.", ActorLabel, DisplacementCm, bWasAdjusted);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
