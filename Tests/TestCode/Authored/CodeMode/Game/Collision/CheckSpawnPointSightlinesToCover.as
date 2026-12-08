/**
 * @version v1
 * @summary Traces eye-height sightlines from spawn points to tactical cover nodes to expose unobstructed spawn-camping lanes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spawn-point-sightlines-to-cover
 */
/**
 * @begin check-spawn-point-sightlines-to-cover
 * @summary Casts visibility line traces between PlayerStart actors and CoverNode tagged actors at eye height to flag exposed sightlines.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for spawn sightline audit.");
}

TArray<AActor> SpawnPoints;
GetAllActorsOfClassWithTag(FName("SpawnPoint"), SpawnPoints);

TArray<AActor> CoverNodes;
GetAllActorsOfClassWithTag(FName("CoverNode"), CoverNodes);

const float64 EyeHeightOffset = 160.0;
const float64 MaxAuditDistance = 8000.0;
int32 TotalPairsTested = 0;
int32 UnobstructedCount = 0;
FJsonArray ExposedLanes;

for (int32 SpawnIdx = 0; SpawnIdx < SpawnPoints.Num(); ++SpawnIdx)
{
	AActor Spawn = SpawnPoints[SpawnIdx];
	if (Spawn == nullptr)
	{
		continue;
	}

	FVector SpawnEye = Spawn.GetActorLocation() + FVector(0.0, 0.0, EyeHeightOffset);
	for (int32 CoverIdx = 0; CoverIdx < CoverNodes.Num(); ++CoverIdx)
	{
		AActor Cover = CoverNodes[CoverIdx];
		if (Cover == nullptr || Cover == Spawn)
		{
			continue;
		}

		FVector CoverEye = Cover.GetActorLocation() + FVector(0.0, 0.0, EyeHeightOffset);
		float64 PairDistance = (CoverEye - SpawnEye).Size();
		if (PairDistance > MaxAuditDistance)
		{
			continue;
		}

		TotalPairsTested += 1;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Spawn);
		Params.AddIgnoredActor(Cover);

		FHitResult Hit;
		bool bBlocked = World.LineTraceSingleByChannel(
			Hit,
			SpawnEye,
			CoverEye,
			ECollisionChannel::ECC_Visibility,
			Params
		);

		if (!bBlocked)
		{
			UnobstructedCount += 1;
			FJsonObject Lane;
			Lane.SetStringField("spawn", Spawn.GetActorNameOrLabel());
			Lane.SetStringField("cover", Cover.GetActorNameOrLabel());
			Lane.SetNumberField("distance", PairDistance);
			ExposedLanes.AddObject(Lane);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("spawnCount", SpawnPoints.Num());
Report.SetNumberField("coverCount", CoverNodes.Num());
Report.SetNumberField("pairsTested", TotalPairsTested);
Report.SetNumberField("unobstructedSightlines", UnobstructedCount);
Report.SetArrayField("exposedLanes", ExposedLanes);

if (UnobstructedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} unobstructed sightlines between spawns and cover nodes.", UnobstructedCount);
}
UE_LOGFMT(LogAngelscript, Log, "Tested {} spawn-to-cover sightlines in {}.", TotalPairsTested, World.GetName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
