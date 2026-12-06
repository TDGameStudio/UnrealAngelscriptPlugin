/**
 * @version v1
 * @summary Audit ACharacter capsule dimensions, floor walkability, and ground trace clearance to detect floating or floor-penetrating characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-capsule-penetration-and-floor
 */
/**
 * @begin audit-character-capsule-penetration-and-floor
 * @summary Checks each character's UCapsuleComponent dimensions and downward line-trace ground clearance against CurrentFloor state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for capsule floor penetration audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
int32 GroundedCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CapsuleComponent == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCapsuleComponent Capsule = Char.CapsuleComponent;
	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	float64 HalfHeight = Capsule.GetScaledCapsuleHalfHeight();
	float64 Radius = Capsule.GetScaledCapsuleRadius();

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
	FVector TraceStart = Center;
	FVector TraceEnd = Center - FVector(0.0, 0.0, HalfHeight + 200.0);

	TArray<AActor> IgnoreActors;
	IgnoreActors.Add(Char);
	FHitResult Hit;
	bool bHitGround = System::LineTraceSingleByChannel(
		TraceStart,
		TraceEnd,
		ECollisionChannel::ECC_Visibility,
		false,
		IgnoreActors,
		EDrawDebugTrace::None,
		Hit,
		true
	);

	bool bIsWalking = MoveComp.IsMovingOnGround();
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
			PenEntry.SetStringField("floorActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "None");
			Issues.AddObject(PenEntry);
		}
		else if (bIsWalking && Clearance > 15.0)
		{
			FJsonObject FloatEntry;
			FloatEntry.SetStringField("actor", Char.GetActorNameOrLabel());
			FloatEntry.SetStringField("issue", "WalkingStateWhileFloatingAboveFloor");
			FloatEntry.SetNumberField("clearanceCm", Clearance);
			Issues.AddObject(FloatEntry);
		}
	}
	else if (bIsWalking)
	{
		FJsonObject VoidEntry;
		VoidEntry.SetStringField("actor", Char.GetActorNameOrLabel());
		VoidEntry.SetStringField("issue", "WalkingStateWithNoGroundTraceHit");
		Issues.AddObject(VoidEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("groundedCount", GroundedCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Capsule floor audit completed for {Characters.Num()} characters ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
