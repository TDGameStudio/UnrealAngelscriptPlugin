/**
 * @version v1
 * @summary Sweeps each elevator platform's bounding volume vertically through its shaft to detect protruding trim or beam obstructions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-elevator-shaft-clearance-sweep
 */
/**
 * @begin verify-elevator-shaft-clearance-sweep
 * @summary Performs vertical SweepMultiByChannel box sweeps matching ElevatorPlatform actors across their vertical travel span.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for elevator shaft clearance sweep.");
}

TArray<AActor> Elevators;
GetAllActorsOfClassWithTag(FName("ElevatorPlatform"), Elevators);

const float64 TravelHeightCm = 1200.0;
int32 ClearShafts = 0;
int32 ObstructedShafts = 0;
FJsonArray ShaftHits;

for (int32 Index = 0; Index < Elevators.Num(); ++Index)
{
	AActor Elevator = Elevators[Index];
	if (Elevator == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Elevator.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent() + FVector(4.0, 4.0, 0.0);
	FCollisionShape PlatformBox = FCollisionShape::MakeBox(Extent);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Elevator);

	TArray<FHitResult> Hits;
	bool bHit = World.SweepMultiByChannel(
		Hits,
		Origin,
		Origin + FVector(0.0, 0.0, TravelHeightCm),
		Elevator.GetActorRotation().Quaternion(),
		ECollisionChannel::ECC_WorldStatic,
		PlatformBox,
		Params
	);

	if (bHit && Hits.Num() > 0)
	{
		ObstructedShafts += 1;
		FJsonObject Item;
		Item.SetStringField("elevator", Elevator.GetActorNameOrLabel());
		Item.SetNumberField("obstructionCount", Hits.Num());
		Item.SetNumberField("firstHitDistanceCm", Hits[0].Distance);
		Item.SetStringField("firstBlocker", Hits[0].GetActor() != nullptr ? Hits[0].GetActor().GetActorNameOrLabel() : "Unknown");
		ShaftHits.AddObject(Item);
	}
	else
	{
		ClearShafts += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("elevatorsAudited", Elevators.Num());
Report.SetNumberField("clearShafts", ClearShafts);
Report.SetNumberField("obstructedShafts", ObstructedShafts);
Report.SetArrayField("shaftObstructions", ShaftHits);

UE_LOGFMT(LogAngelscript, Log, "Elevator shaft clearance audit: {} clear, {} obstructed.", ClearShafts, ObstructedShafts);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
