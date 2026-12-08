/**
 * @version v1
 * @summary Audits teleporter destination markers with capsule overlap sweeps and downward floor traces to prevent players from spawning embedded or falling into void.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-teleporter-dest-clearance-floor-trace
 */
/**
 * @begin check-teleporter-dest-clearance-floor-trace
 * @summary Sweeps a player-sized capsule and casts a downward floor ray at every TeleporterTarget actor to validate safe landing clearance.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for teleporter destination clearance audit.");
}

const float32 PlayerRadiusCm = 42.0f;
const float32 PlayerHalfHeightCm = 92.0f;
const float64 MaxFloorDropCm = 300.0;

TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("TeleporterTarget"), Targets);

int32 SafeDestinations = 0;
int32 UnsafeDestinations = 0;
FJsonArray UnsafeEntries;

for (int32 Idx = 0; Idx < Targets.Num(); ++Idx)
{
	AActor Target = Targets[Idx];
	if (Target == nullptr)
	{
		continue;
	}

	FVector DestLoc = Target.GetActorLocation();
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Target);

	FHitResult SweepHit;
	bool bBlocked = World.SweepSingleByChannel(
		SweepHit,
		DestLoc + FVector(0.0, 0.0, PlayerHalfHeightCm),
		DestLoc + FVector(0.0, 0.0, PlayerHalfHeightCm + 2.0),
		FQuat::Identity,
		ECollisionChannel::ECC_Visibility,
		FCollisionShape::MakeCapsule(PlayerRadiusCm, PlayerHalfHeightCm),
		QueryParams
	);

	FHitResult FloorHit;
	bool bHasFloor = World.LineTraceSingleByChannel(
		FloorHit,
		DestLoc + FVector(0.0, 0.0, 20.0),
		DestLoc - FVector(0.0, 0.0, MaxFloorDropCm),
		ECollisionChannel::ECC_Visibility,
		QueryParams
	);

	FJsonArray Issues;
	if (bBlocked)
	{
		Issues.AddString("destination-capsule-blocked-by-geometry");
	}
	if (!bHasFloor)
	{
		Issues.AddString("no-solid-floor-below-teleporter-destination");
	}

	if (Issues.Num() > 0)
	{
		UnsafeDestinations += 1;
		FJsonObject Item;
		Item.SetStringField("target", Target.GetActorNameOrLabel());
		Item.SetBoolField("blockedByGeometry", bBlocked);
		Item.SetBoolField("hasFloor", bHasFloor);
		Item.SetNumberField("floorDropCm", bHasFloor ? FloorHit.Distance : -1.0);
		Item.SetArrayField("issues", Issues);
		UnsafeEntries.AddObject(Item);
	}
	else
	{
		SafeDestinations += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalTeleporterTargets", Targets.Num());
Report.SetNumberField("safeDestinations", SafeDestinations);
Report.SetNumberField("unsafeDestinations", UnsafeDestinations);
Report.SetArrayField("unsafeEntries", UnsafeEntries);

UE_LOGFMT(LogAngelscript, Log, "Teleporter clearance audit: {} unsafe destinations out of {} targets.", UnsafeDestinations, Targets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
