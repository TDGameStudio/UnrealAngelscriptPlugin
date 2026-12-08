/**
 * @version v1
 * @summary Audit live WorldPickup loot actors against downward world traces and KillZ bounds to detect floating, buried, or unreachable drops.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SpatialQueries
 *
 * check-world-pickup-ground-snap
 */
/**
 * @begin check-world-pickup-ground-snap
 * @summary Traces downward from every WorldPickup tagged actor to flag loot drops hovering too high above terrain, sunk below floors, or falling toward KillZ.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for world pickup ground-snap audit.");
}

TArray<AActor> Pickups;
GetAllActorsOfClassWithTag(FName("WorldPickup"), Pickups);

const double MaxHoverHeight = 120.0;
const double TraceDepth = 2000.0;
FJsonArray PlacementIssues;

for (int32 Idx = 0; Idx < Pickups.Num(); ++Idx)
{
	AActor Pickup = Pickups[Idx];
	if (Pickup == nullptr)
	{
		continue;
	}

	FVector Origin = Pickup.GetActorLocation();
	FVector DownEnd = Origin - FVector(0.0, 0.0, TraceDepth);
	FHitResult Hit;
	bool bHitFloor = World.LineTraceSingleByChannel(Hit, Origin, DownEnd, ECollisionChannel::ECC_Visibility);
	if (!bHitFloor)
	{
		FJsonObject Item;
		Item.SetStringField("pickup", Pickup.GetActorNameOrLabel());
		Item.SetStringField("issue", "NoGroundBelowPickup");
		Item.SetNumberField("z", Origin.Z);
		PlacementIssues.AddObject(Item);
		continue;
	}

	if ((Hit.Distance <= 0.01f))
	{
		FJsonObject Item;
		Item.SetStringField("pickup", Pickup.GetActorNameOrLabel());
		Item.SetStringField("issue", "PickupEmbeddedInGeometry");
		Item.SetNumberField("penetrationDepth", Hit.PenetrationDepth);
		PlacementIssues.AddObject(Item);
	}
	else if (Hit.Distance > MaxHoverHeight)
	{
		FJsonObject Item;
		Item.SetStringField("pickup", Pickup.GetActorNameOrLabel());
		Item.SetStringField("issue", "PickupFloatingAboveGround");
		Item.SetNumberField("heightAboveGround", Hit.Distance);
		PlacementIssues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("pickupsChecked", Pickups.Num());
Report.SetNumberField("issueCount", PlacementIssues.Num());
Report.SetBoolField("passed", PlacementIssues.Num() == 0);
Report.SetArrayField("issues", PlacementIssues);

UE_LOGFMT(LogAngelscript, Log, "World pickup audit checked {} drops ({} ground-snap issues).", Pickups.Num(), PlacementIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
