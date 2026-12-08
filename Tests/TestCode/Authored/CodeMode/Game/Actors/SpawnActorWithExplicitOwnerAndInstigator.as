/**
 * @version v1
 * @summary Spawns a transient actor with explicit Owner and Instigator assigned via FActorSpawnParameters and verifies ownership links.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-actor-with-explicit-owner-and-instigator
 */
/**
 * @begin spawn-actor-with-explicit-owner-and-instigator
 * @summary Locates a world APawn to serve as Owner and Instigator in FActorSpawnParameters, verifies GetOwner and GetInstigator on the spawned actor, and cleans up.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);
APawn InstigatorPawn = Pawns.Num() > 0 ? Pawns[0] : nullptr;

FActorSpawnParameters Params;
Params.SetOwner(InstigatorPawn);
Params.SetInstigator(InstigatorPawn);
Params.SetSpawnCollisionHandlingOverride(ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

FVector SpawnPos = InstigatorPawn != nullptr ? InstigatorPawn.GetActorLocation() + FVector(0.0, 0.0, 120.0) : FVector(0.0, 0.0, 120.0);
FTransform SpawnTransform(FRotator::ZeroRotator, SpawnPos);
AActor OwnedActor = SpawnActor(AActor::StaticClass(), SpawnTransform, Params);
if (OwnedActor == nullptr)
{
	Throw("Failed to spawn owned actor with explicit FActorSpawnParameters.");
}

AActor ResolvedOwner = OwnedActor.GetOwner();
APawn ResolvedInstigator = OwnedActor.GetInstigator();
bool bOwnerMatches = (ResolvedOwner == InstigatorPawn);
bool bInstigatorMatches = (ResolvedInstigator == InstigatorPawn);
FString SpawnedName = OwnedActor.GetActorNameOrLabel();

OwnedActor.DestroyActor();

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetStringField("spawnedActor", SpawnedName);
Report.SetBoolField("hadPawnInWorld", InstigatorPawn != nullptr);
Report.SetStringField("ownerName", ResolvedOwner != nullptr ? ResolvedOwner.GetActorNameOrLabel() : "None");
Report.SetStringField("instigatorName", ResolvedInstigator != nullptr ? ResolvedInstigator.GetActorNameOrLabel() : "None");
Report.SetBoolField("ownerMatches", bOwnerMatches);
Report.SetBoolField("instigatorMatches", bInstigatorMatches);

UE_LOGFMT(LogAngelscript, Log, "Verified owner/instigator propagation on {} (ownerMatches={}, instigatorMatches={}).", SpawnedName, bOwnerMatches, bInstigatorMatches);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
