/**
 * @version v1
 * @summary Detects runaway stray projectiles that have escaped playable world bounds or drifted far from active players.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ProjectileMovement
 *
 * detect-out-of-bounds-stray-projectiles
 */
/**
 * @begin detect-out-of-bounds-stray-projectiles
 * @summary Evaluates world coordinates of all active projectile actors against world origin and player centroid distance thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for out-of-bounds projectile audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FVector PlayerCentroid = FVector::ZeroVector;
int32 PlayerPawnCount = 0;
for (int32 PCIdx = 0; PCIdx < Controllers.Num(); ++PCIdx)
{
	APlayerController PC = Controllers[PCIdx];
	if (PC != nullptr && PC.GetPawn() != nullptr)
	{
		PlayerCentroid += PC.GetPawn().GetActorLocation();
		PlayerPawnCount += 1;
	}
}
if (PlayerPawnCount > 0)
{
	PlayerCentroid = PlayerCentroid / float64(PlayerPawnCount);
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const float64 MaxWorldCoordCm = 200000.0;
const float64 MaxDistanceFromPlayersCm = 50000.0;
int32 CheckedProjectiles = 0;
FJsonArray StrayProjectiles;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UProjectileMovementComponent> ProjComps;
	Actor.GetComponentsByClass(ProjComps);
	if (ProjComps.Num() == 0)
	{
		continue;
	}

	CheckedProjectiles += 1;
	FVector Loc = Actor.GetActorLocation();
	float64 DistFromOrigin = Loc.Size();
	float64 DistFromPlayers = PlayerPawnCount > 0 ? Loc.Distance(PlayerCentroid) : DistFromOrigin;

	if (DistFromOrigin > MaxWorldCoordCm || (PlayerPawnCount > 0 && DistFromPlayers > MaxDistanceFromPlayersCm))
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("distanceFromOriginCm", DistFromOrigin);
		Item.SetNumberField("distanceFromPlayersCm", DistFromPlayers);
		Item.SetNumberField("x", Loc.X);
		Item.SetNumberField("y", Loc.Y);
		Item.SetNumberField("z", Loc.Z);
		StrayProjectiles.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Stray projectile {} is {} cm from players (origin dist={} cm).", Actor.GetActorNameOrLabel(), DistFromPlayers, DistFromOrigin);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedProjectiles", CheckedProjectiles);
Report.SetNumberField("strayProjectileCount", StrayProjectiles.Num());
Report.SetArrayField("strayProjectiles", StrayProjectiles);

UE_LOGFMT(LogAngelscript, Log, "Out-of-bounds projectile audit: {} stray projectiles out of {} checked.", StrayProjectiles.Num(), CheckedProjectiles);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
