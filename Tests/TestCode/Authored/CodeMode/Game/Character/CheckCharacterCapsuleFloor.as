/**
 * @version v1
 * @summary Audit ACharacter capsule dimensions, floor walkability, and ground trace clearance to detect floating or floor-penetrating characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * check-character-capsule-floor
 */
/**
 * @begin check-character-capsule-floor
 * @summary Checks each character's UCapsuleComponent dimensions and downward line-trace ground clearance against CurrentFloor state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for capsule floor check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
int32 GroundedCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr)
	{
		continue;
	}

	UCapsuleComponent Capsule = Cast<UCapsuleComponent>(Char.GetRootComponent());
	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();
	if (Capsule == nullptr || MoveComp == nullptr)
	{
		continue;
	}

	float64 ScaleZ = FMath::Abs(Char.GetActorScale3D().Z);
	float64 ScaleXY = FMath::Max(FMath::Abs(Char.GetActorScale3D().X), FMath::Abs(Char.GetActorScale3D().Y));
	float64 HalfHeight = float64(Capsule.GetUnscaledCapsuleHalfHeight()) * ScaleZ;
	float64 Radius = float64(Capsule.GetUnscaledCapsuleRadius()) * ScaleXY;

	if (Radius <= 0.0 || HalfHeight < Radius)
	{
		FJsonObject BadGeom;
		BadGeom.SetStringField("actor", Char.GetActorNameOrLabel());
		BadGeom.SetStringField("issue", "DegenerateCapsuleDimensions");
		BadGeom.SetNumberField("radius", Radius);
		BadGeom.SetNumberField("halfHeight", HalfHeight);
		Issues.AddObject(BadGeom);
		continue;
	}

	FVector Center = Capsule.GetWorldLocation();
	FVector TraceEnd = Center - FVector(0.0, 0.0, HalfHeight + 200.0);

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Char);
	bool bHitGround = World.LineTraceSingleByChannel(Hit, Center, TraceEnd, ECollisionChannel::ECC_Visibility, Params);

	bool bIsWalking = MoveComp.IsWalking();
	if (bIsWalking)
	{
		GroundedCount += 1;
	}

	if (bHitGround)
	{
		float64 FootZ = Center.Z - HalfHeight;
		float64 Clearance = FootZ - Hit.ImpactPoint.Z;

		if (Clearance < -5.0)
		{
			FJsonObject PenEntry;
			PenEntry.SetStringField("actor", Char.GetActorNameOrLabel());
			PenEntry.SetStringField("issue", "CapsulePenetratingFloor");
			PenEntry.SetNumberField("penetrationDepthCm", -Clearance);
			Issues.AddObject(PenEntry);
		}
		else if (bIsWalking && Clearance > 15.0)
		{
			FJsonObject FloatEntry;
			FloatEntry.SetStringField("actor", Char.GetActorNameOrLabel());
			FloatEntry.SetStringField("issue", "WalkingWhileFloatingAboveFloor");
			FloatEntry.SetNumberField("clearanceCm", Clearance);
			Issues.AddObject(FloatEntry);
		}
	}
	else if (bIsWalking)
	{
		FJsonObject NoFloor;
		NoFloor.SetStringField("actor", Char.GetActorNameOrLabel());
		NoFloor.SetStringField("issue", "WalkingWithoutFloorHit");
		Issues.AddObject(NoFloor);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("groundedCount", GroundedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Capsule floor check: {} characters, {} grounded, {} issues.", Characters.Num(), GroundedCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
