/**
 * @version v1
 * @summary Validates checkpoint trigger volumes by tracing downward to walkable floor geometry to catch floating or unreachably buried triggers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-ckpt-trigger-ground-projection-bounds
 */
/**
 * @begin check-ckpt-trigger-ground-projection-bounds
 * @summary Projects CheckpointTrigger bounding bottoms downward via line trace to ensure triggers rest cleanly on reachable terrain.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for checkpoint trigger ground projection audit.");
}

const float64 MaxFloatingGapCm = 120.0;
const float64 TraceRangeCm = 2000.0;

TArray<AActor> Checkpoints;
GetAllActorsOfClassWithTag(FName("CheckpointTrigger"), Checkpoints);

int32 GroundedCount = 0;
int32 MisplacedCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Checkpoints.Num(); ++Idx)
{
	AActor Checkpoint = Checkpoints[Idx];
	if (Checkpoint == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Checkpoint.GetActorBounds(false, Origin, Extent);
	FVector BottomCenter = FVector(Origin.X, Origin.Y, Origin.Z - Extent.Z);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Checkpoint);

	FHitResult Hit;
	bool bHitGround = World.LineTraceSingleByChannel(
		Hit,
		BottomCenter + FVector(0.0, 0.0, 20.0),
		BottomCenter - FVector(0.0, 0.0, TraceRangeCm),
		ECollisionChannel::ECC_Visibility,
		QueryParams
	);

	float64 GapToFloor = bHitGround ? (Hit.Distance - 20.0) : -1.0;
	if (!bHitGround || GapToFloor > MaxFloatingGapCm)
	{
		MisplacedCount += 1;
		FJsonObject Item;
		Item.SetStringField("checkpoint", Checkpoint.GetActorNameOrLabel());
		Item.SetBoolField("hitGround", bHitGround);
		Item.SetNumberField("gapToFloorCm", GapToFloor);
		Item.SetStringField("issue", bHitGround ? "floating-above-walkable-floor" : "no-floor-detected-below-checkpoint");
		Findings.AddObject(Item);
	}
	else
	{
		GroundedCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalCheckpointTriggers", Checkpoints.Num());
Report.SetNumberField("groundedCount", GroundedCount);
Report.SetNumberField("misplacedCount", MisplacedCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Checkpoint trigger ground audit: {} of {} triggers are floating or lack floor support.", MisplacedCount, Checkpoints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
