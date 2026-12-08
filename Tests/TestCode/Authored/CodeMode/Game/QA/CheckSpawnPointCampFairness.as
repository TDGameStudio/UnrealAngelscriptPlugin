/**
 * @version v1
 * @summary Audit all APlayerStart spawn points for enemy proximity and unobstructed enemy line-of-sight to detect spawn-camping vulnerabilities.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SpatialQueries
 *
 * check-spawn-point-camp-fairness
 */
/**
 * @begin check-spawn-point-camp-fairness
 * @summary Evaluates nearest hostile pawn distance and sightline exposure for every APlayerStart to flag unsafe or spawn-campable respawn locations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for spawn-point fairness audit.");
}

TArray<APlayerStart> SpawnPoints;
GetAllActorsOfClass(SpawnPoints);
TArray<ACharacter> ActiveCharacters;
GetAllActorsOfClass(ActiveCharacters);

const double SafeSpawnRadius = 1200.0;
const double SightlineCheckRadius = 3000.0;
FJsonArray UnsafeSpawns;

for (int32 SIdx = 0; SIdx < SpawnPoints.Num(); ++SIdx)
{
	APlayerStart Spawn = SpawnPoints[SIdx];
	if (Spawn == nullptr)
	{
		continue;
	}

	FVector SpawnEye = Spawn.GetActorLocation() + FVector(0.0, 0.0, 64.0);
	double NearestCharDist = 9999999.0;
	int32 DirectSightlineCount = 0;

	for (int32 CIdx = 0; CIdx < ActiveCharacters.Num(); ++CIdx)
	{
		ACharacter CharActor = ActiveCharacters[CIdx];
		if (CharActor == nullptr)
		{
			continue;
		}

		FVector CharEye = CharActor.GetActorLocation() + FVector(0.0, 0.0, 64.0);
		double Dist = SpawnEye.Distance(CharEye);
		if (Dist < NearestCharDist)
		{
			NearestCharDist = Dist;
		}

		if (Dist <= SightlineCheckRadius)
		{
			FHitResult Hit;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(Spawn);
			Params.AddIgnoredActor(CharActor);
			bool bOccluded = World.LineTraceSingleByChannel(Hit, CharEye, SpawnEye, ECollisionChannel::ECC_Visibility, Params);
			if (!bOccluded)
			{
				DirectSightlineCount += 1;
			}
		}
	}

	bool bTooClose = ActiveCharacters.Num() > 0 && NearestCharDist < SafeSpawnRadius;
	if (bTooClose || DirectSightlineCount >= 2)
	{
		FJsonObject Item;
		Item.SetStringField("playerStart", Spawn.GetActorNameOrLabel());
		Item.SetNumberField("nearestCharacterDist", NearestCharDist);
		Item.SetNumberField("exposedSightlines", DirectSightlineCount);
		Item.SetBoolField("campProximityViolation", bTooClose);
		UnsafeSpawns.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("spawnPointCount", SpawnPoints.Num());
Report.SetNumberField("unsafeSpawnCount", UnsafeSpawns.Num());
Report.SetBoolField("passed", UnsafeSpawns.Num() == 0);
Report.SetArrayField("unsafeSpawns", UnsafeSpawns);

UE_LOGFMT(LogAngelscript, Log, "Spawn fairness audit evaluated {} PlayerStarts ({} camp-vulnerable).", SpawnPoints.Num(), UnsafeSpawns.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
