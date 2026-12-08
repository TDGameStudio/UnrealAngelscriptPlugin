/**
 * @version v1
 * @summary Sweeps a standard character capsule through tagged doorway markers to verify unobstructed passage clearance.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-doorway-capsule-clearance
 */
/**
 * @begin verify-doorway-capsule-clearance
 * @summary Performs horizontal capsule sweeps across Doorway tagged actors and reports any blocking frame or prop geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for doorway clearance sweeps.");
}

TArray<AActor> Doorways;
GetAllActorsOfClassWithTag(FName("Doorway"), Doorways);

const float32 CapsuleRadius = 42.0f;
const float32 CapsuleHalfHeight = 96.0f;
const float64 SweepHalfSpan = 150.0;
FCollisionShape CharacterCapsule = FCollisionShape::MakeCapsule(CapsuleRadius, CapsuleHalfHeight);

int32 ClearDoorways = 0;
int32 BlockedDoorways = 0;
FJsonArray Obstructions;

for (int32 Index = 0; Index < Doorways.Num(); ++Index)
{
	AActor Door = Doorways[Index];
	if (Door == nullptr)
	{
		continue;
	}

	FVector Forward = Door.GetActorRotation().Vector().GetSafeNormal();
	FVector Center = Door.GetActorLocation() + FVector(0.0, 0.0, float64(CapsuleHalfHeight) + 2.0);
	FVector Start = Center - Forward * SweepHalfSpan;
	FVector End = Center + Forward * SweepHalfSpan;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Door);

	FHitResult Hit;
	bool bHit = World.SweepSingleByChannel(
		Hit,
		Start,
		End,
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		CharacterCapsule,
		Params
	);

	if (bHit)
	{
		BlockedDoorways += 1;
		FJsonObject Entry;
		Entry.SetStringField("doorway", Door.GetActorNameOrLabel());
		Entry.SetBoolField("startPenetrating", Hit.GetbStartPenetrating());
		Entry.SetNumberField("hitDistance", Hit.Distance);
		Entry.SetStringField("blocker", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
		Obstructions.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Doorway {} blocked during capsule sweep at {} cm.", Door.GetActorNameOrLabel(), Hit.Distance);
	}
	else
	{
		ClearDoorways += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("doorwaysAudited", Doorways.Num());
Report.SetNumberField("clearDoorways", ClearDoorways);
Report.SetNumberField("blockedDoorways", BlockedDoorways);
Report.SetArrayField("obstructions", Obstructions);

UE_LOGFMT(LogAngelscript, Log, "Doorway clearance audit complete: {} clear, {} blocked.", ClearDoorways, BlockedDoorways);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
