/**
 * @version v1
 * @summary Uses sphere overlap queries around pickup spawn points to detect crowded or intersecting blocking geometry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-overlap-crowding-around-pickups
 */
/**
 * @begin detect-overlap-crowding-around-pickups
 * @summary Runs OverlapMultiByChannel with an interaction sphere around PickupSpawn actors and flags excessive nearby colliders.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for pickup crowding overlap audit.");
}

TArray<AActor> Pickups;
GetAllActorsOfClassWithTag(FName("PickupSpawn"), Pickups);

const float32 InteractionRadius = 90.0f;
const int32 MaxAllowedOverlaps = 2;
FCollisionShape ProbeSphere = FCollisionShape::MakeSphere(InteractionRadius);

int32 CrowdedCount = 0;
FJsonArray CrowdedList;

for (int32 Index = 0; Index < Pickups.Num(); ++Index)
{
	AActor Pickup = Pickups[Index];
	if (Pickup == nullptr)
	{
		continue;
	}

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Pickup);

	TArray<FOverlapResult> Overlaps;
	World.OverlapMultiByChannel(
		Overlaps,
		Pickup.GetActorLocation() + FVector(0.0, 0.0, 40.0),
		FQuat::Identity,
		ECollisionChannel::ECC_WorldDynamic,
		ProbeSphere,
		Params
	);

	if (Overlaps.Num() > MaxAllowedOverlaps)
	{
		CrowdedCount += 1;
		FJsonObject Item;
		Item.SetStringField("pickup", Pickup.GetActorNameOrLabel());
		Item.SetNumberField("overlapCount", Overlaps.Num());
		CrowdedList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("pickupsAudited", Pickups.Num());
Report.SetNumberField("crowdedPickups", CrowdedCount);
Report.SetArrayField("crowdedList", CrowdedList);

UE_LOGFMT(LogAngelscript, Log, "Pickup crowding audit checked {} spawns; {} exceeded {} overlaps.", Pickups.Num(), CrowdedCount, MaxAllowedOverlaps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
