/**
 * @version v1
 * @summary Performs a deferred actor spawn so tags, scale, and tick interval are configured before FinishSpawningActor runs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-deferred-actor-with-pre-finish-setup
 */
/**
 * @begin spawn-deferred-actor-with-pre-finish-setup
 * @summary Spawns an ATargetPoint in deferred mode, applies initial tags and tick throttling, and commits it with FinishSpawningActor.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for deferred actor spawning.");
}

FVector SpawnPos(320.0, -180.0, 120.0);
FRotator SpawnRot(0.0, 45.0, 0.0);
FTransform SpawnTransform(SpawnRot, SpawnPos, FVector(1.25, 1.25, 1.25));

AActor DeferredActor = SpawnActor(ATargetPoint::StaticClass(), SpawnPos, SpawnRot, NAME_None, true);
if (DeferredActor == nullptr)
{
	Throw("Deferred Actor::SpawnActor returned nullptr for ATargetPoint.");
}

DeferredActor.Tags.Add(FName("DeferredSpawned"));
DeferredActor.Tags.Add(FName("PreConfiguredMarker"));
if (DeferredActor.GetRootComponent() != nullptr) { DeferredActor.GetRootComponent().SetComponentTickEnabled(true); }
DeferredActor.SetActorTickInterval(0.25);
if (DeferredActor.GetRootComponent() != nullptr) { DeferredActor.GetRootComponent().SetHiddenInGame(false, true); }

FinishSpawningActor(DeferredActor, SpawnTransform);

FVector FinalPos = DeferredActor.GetActorLocation();
FVector FinalScale = DeferredActor.GetActorScale3D();
float32 TickInterval = DeferredActor.GetRootComponent() != nullptr ? DeferredActor.GetRootComponent().GetComponentTickInterval() : 0.25f;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetStringField("actor", DeferredActor.GetActorNameOrLabel());
Report.SetNumberField("finalX", FinalPos.X);
Report.SetNumberField("finalY", FinalPos.Y);
Report.SetNumberField("finalZ", FinalPos.Z);
Report.SetNumberField("scaleX", FinalScale.X);
Report.SetNumberField("tickInterval", TickInterval);
Report.SetNumberField("tagCount", DeferredActor.Tags.Num());

UE_LOGFMT(LogAngelscript, Log, "Completed deferred spawn for {} with tick interval {}.", DeferredActor.GetActorNameOrLabel(), TickInterval);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
