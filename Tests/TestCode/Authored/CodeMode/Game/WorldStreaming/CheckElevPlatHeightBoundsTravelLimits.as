/**
 * @version v1
 * @summary Audits runtime elevator platform actors against upward and downward shaft line traces to detect platforms drifted outside valid travel envelopes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-elev-plat-height-bounds-travel-limits
 */
/**
 * @begin check-elev-plat-height-bounds-travel-limits
 * @summary Traces upward and downward from each Elevator actor to verify shaft clearance and detect platforms clipped into ceilings or floors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for elevator travel bounds audit.");
}

const float64 MaxShaftProbeCm = 12000.0;
const float64 MinHeadroomCm = 200.0;

TArray<AActor> Elevators;
GetAllActorsOfClassWithTag(n"Elevator", Elevators);

int32 AuditedElevators = 0;
int32 OutOfBoundsCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Elevators.Num(); ++Idx)
{
	AActor Elevator = Elevators[Idx];
	if (Elevator == nullptr)
	{
		continue;
	}

	AuditedElevators += 1;
	FVector Origin;
	FVector Extent;
	Elevator.GetActorBounds(false, Origin, Extent);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Elevator);

	FHitResult UpHit;
	FVector UpStart = Origin + FVector(0.0, 0.0, Extent.Z + 5.0);
	FVector UpEnd = UpStart + FVector(0.0, 0.0, MaxShaftProbeCm);
	bool bHitCeiling = System::LineTraceSingleByChannel(UpHit, UpStart, UpEnd, ECollisionChannel::ECC_Visibility, QueryParams);

	FHitResult DownHit;
	FVector DownStart = Origin - FVector(0.0, 0.0, Extent.Z + 5.0);
	FVector DownEnd = DownStart - FVector(0.0, 0.0, MaxShaftProbeCm);
	bool bHitShaftFloor = System::LineTraceSingleByChannel(DownHit, DownStart, DownEnd, ECollisionChannel::ECC_Visibility, QueryParams);

	FJsonArray Issues;
	if (bHitCeiling && UpHit.Distance < MinHeadroomCm)
	{
		Issues.AddString("insufficient-ceiling-headroom");
	}
	if (!bHitShaftFloor)
	{
		Issues.AddString("no-shaft-floor-detected-below-platform");
	}

	if (Issues.Num() > 0)
	{
		OutOfBoundsCount += 1;
		FJsonObject Item;
		Item.SetStringField("elevator", Elevator.GetActorNameOrLabel());
		Item.SetNumberField("currentZ", Origin.Z);
		Item.SetNumberField("ceilingDistanceCm", bHitCeiling ? UpHit.Distance : -1.0);
		Item.SetNumberField("floorDistanceCm", bHitShaftFloor ? DownHit.Distance : -1.0);
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedElevators", AuditedElevators);
Report.SetNumberField("outOfBoundsCount", OutOfBoundsCount);
Report.SetArrayField("findings", Findings);

Log(f"Elevator travel bounds audit: {OutOfBoundsCount} of {AuditedElevators} elevators flagged for headroom or shaft floor anomalies.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
