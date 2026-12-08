/**
 * @version v1
 * @summary Verifies solid physics-enabled floor collision beneath enemy spawn points so ragdolls do not fall through the floor.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-ragdoll-drop-floor-support-spawns
 */
/**
 * @begin check-ragdoll-drop-floor-support-spawns
 * @summary Traces downward beneath EnemySpawn actors and verifies the supporting hit component has physics collision enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for ragdoll floor support audit.");
}

TArray<AActor> Spawns;
GetAllActorsOfClassWithTag(FName("EnemySpawn"), Spawns);

const float64 MaxDropCm = 300.0;
int32 SolidSupportCount = 0;
int32 QueryOnlyFloorCount = 0;
int32 NoFloorCount = 0;
FJsonArray RiskSpawns;

for (int32 Index = 0; Index < Spawns.Num(); ++Index)
{
	AActor Spawn = Spawns[Index];
	if (Spawn == nullptr)
	{
		continue;
	}

	FVector Origin = Spawn.GetActorLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Spawn);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(
		Hit,
		Origin + FVector(0.0, 0.0, 40.0),
		Origin - FVector(0.0, 0.0, MaxDropCm),
		ECollisionChannel::ECC_PhysicsBody,
		Params
	);

	if (!bHit || Hit.GetComponent() == nullptr)
	{
		NoFloorCount += 1;
		FJsonObject Risk;
		Risk.SetStringField("spawn", Spawn.GetActorNameOrLabel());
		Risk.SetStringField("issue", "NoPhysicsFloorWithin300Cm");
		RiskSpawns.AddObject(Risk);
		continue;
	}

	ECollisionEnabled Mode = Hit.GetComponent().GetCollisionEnabled();
	if (Mode == ECollisionEnabled::QueryAndPhysics || Mode == ECollisionEnabled::PhysicsOnly)
	{
		SolidSupportCount += 1;
	}
	else
	{
		QueryOnlyFloorCount += 1;
		FJsonObject Risk;
		Risk.SetStringField("spawn", Spawn.GetActorNameOrLabel());
		Risk.SetStringField("issue", "FloorLacksPhysicsCollision");
		Risk.SetStringField("floorActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
		RiskSpawns.AddObject(Risk);
	}
}

FJsonObject Report;
Report.SetNumberField("enemySpawnsAudited", Spawns.Num());
Report.SetNumberField("solidSupportCount", SolidSupportCount);
Report.SetNumberField("queryOnlyFloorCount", QueryOnlyFloorCount);
Report.SetNumberField("noFloorCount", NoFloorCount);
Report.SetArrayField("riskSpawns", RiskSpawns);

UE_LOGFMT(LogAngelscript, Log, "Ragdoll floor support audit: {} solid, {} query-only, {} missing floor.", SolidSupportCount, QueryOnlyFloorCount, NoFloorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
