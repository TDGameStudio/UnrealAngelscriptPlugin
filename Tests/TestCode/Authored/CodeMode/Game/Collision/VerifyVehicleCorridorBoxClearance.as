/**
 * @version v1
 * @summary Sweeps a vehicle-sized collision box along sequential road nodes to catch narrow chokepoints or low overhead signs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-vehicle-corridor-box-clearance
 */
/**
 * @begin verify-vehicle-corridor-box-clearance
 * @summary Executes box sweeps matching a standard vehicle envelope between consecutive RoadNode actors and reports blocking obstacles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for vehicle corridor sweep audit.");
}

TArray<AActor> RoadNodes;
GetAllActorsOfClassWithTag(FName("RoadNode"), RoadNodes);

FCollisionShape VehicleBox = FCollisionShape::MakeBox(FVector(210.0, 105.0, 90.0));
int32 SegmentsTested = 0;
int32 BlockedSegments = 0;
FJsonArray Blockers;

for (int32 Index = 0; Index + 1 < RoadNodes.Num(); ++Index)
{
	AActor NodeA = RoadNodes[Index];
	AActor NodeB = RoadNodes[Index + 1];
	if (NodeA == nullptr || NodeB == nullptr)
	{
		continue;
	}

	SegmentsTested += 1;
	FVector Start = NodeA.GetActorLocation() + FVector(0.0, 0.0, 110.0);
	FVector End = NodeB.GetActorLocation() + FVector(0.0, 0.0, 110.0);
	FQuat SegmentRot = (End - Start).GetSafeNormal().Rotation().Quaternion();

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(NodeA);
	Params.AddIgnoredActor(NodeB);

	FHitResult Hit;
	bool bBlocked = World.SweepSingleByChannel(
		Hit,
		Start,
		End,
		SegmentRot,
		ECollisionChannel::ECC_Vehicle,
		VehicleBox,
		Params
	);

	if (bBlocked)
	{
		BlockedSegments += 1;
		FJsonObject Item;
		Item.SetStringField("fromNode", NodeA.GetActorNameOrLabel());
		Item.SetStringField("toNode", NodeB.GetActorNameOrLabel());
		Item.SetNumberField("distanceCm", Hit.Distance);
		Item.SetStringField("obstacle", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
		Blockers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("roadNodesFound", RoadNodes.Num());
Report.SetNumberField("segmentsTested", SegmentsTested);
Report.SetNumberField("blockedSegments", BlockedSegments);
Report.SetArrayField("blockers", Blockers);

UE_LOGFMT(LogAngelscript, Log, "Vehicle corridor box-sweep audit tested {} segments: {} blocked.", SegmentsTested, BlockedSegments);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
