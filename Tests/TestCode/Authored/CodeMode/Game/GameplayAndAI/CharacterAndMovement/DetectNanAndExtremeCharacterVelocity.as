/**
 * @version v1
 * @summary Scan live ACharacter movement components for NaN, infinite, or extreme velocity and acceleration values.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * detect-nan-and-extreme-character-velocity
 */
/**
 * @begin detect-nan-and-extreme-character-velocity
 * @summary Validates finiteness and physical speed bounds on UCharacterMovementComponent velocity, acceleration, and last update velocity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character velocity sanity check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

float64 HardSpeedCeiling = 10000.0;
FJsonArray NanViolations;
FJsonArray SpeedSpikes;
float64 MaxObservedSpeed = 0.0;
FString FastestActor = "";

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	FVector Vel = MoveComp.Velocity;
	FVector Accel = MoveComp.GetCurrentAcceleration();
	FVector Loc = Char.GetActorLocation();

	bool bVelNan = !Math::IsFinite(Vel.X) || !Math::IsFinite(Vel.Y) || !Math::IsFinite(Vel.Z);
	bool bAccelNan = !Math::IsFinite(Accel.X) || !Math::IsFinite(Accel.Y) || !Math::IsFinite(Accel.Z);
	bool bLocNan = !Math::IsFinite(Loc.X) || !Math::IsFinite(Loc.Y) || !Math::IsFinite(Loc.Z);

	if (bVelNan || bAccelNan || bLocNan)
	{
		FJsonObject NanEntry;
		NanEntry.SetStringField("actor", Char.GetActorNameOrLabel());
		NanEntry.SetBoolField("velocityNonFinite", bVelNan);
		NanEntry.SetBoolField("accelerationNonFinite", bAccelNan);
		NanEntry.SetBoolField("locationNonFinite", bLocNan);
		NanViolations.AddObject(NanEntry);
		Warning(f"Non-finite kinematics on {Char.GetActorNameOrLabel()}.");
		continue;
	}

	float64 Speed = Vel.Size();
	if (Speed > MaxObservedSpeed)
	{
		MaxObservedSpeed = Speed;
		FastestActor = Char.GetActorNameOrLabel();
	}

	float64 DynamicCeiling = Math::Max(MoveComp.MaxWalkSpeed * 4.0, HardSpeedCeiling);
	if (Speed > DynamicCeiling)
	{
		FJsonObject SpikeEntry;
		SpikeEntry.SetStringField("actor", Char.GetActorNameOrLabel());
		SpikeEntry.SetNumberField("speedCmPerSec", Speed);
		SpikeEntry.SetNumberField("maxWalkSpeed", MoveComp.MaxWalkSpeed);
		SpikeEntry.SetNumberField("threshold", DynamicCeiling);
		SpikeEntry.SetStringField("movementMode", f"{MoveComp.MovementMode}");
		SpeedSpikes.AddObject(SpikeEntry);
		Warning(f"Extreme velocity spike on {Char.GetActorNameOrLabel()}: {Speed} cm/s.");
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedCharacters", Characters.Num());
Report.SetNumberField("maxObservedSpeed", MaxObservedSpeed);
Report.SetStringField("fastestActor", FastestActor);
Report.SetNumberField("nanViolationCount", NanViolations.Num());
Report.SetNumberField("speedSpikeCount", SpeedSpikes.Num());
Report.SetArrayField("nanViolations", NanViolations);
Report.SetArrayField("speedSpikes", SpeedSpikes);

Log(f"Velocity sanity scan: {NanViolations.Num()} NaN/Inf and {SpeedSpikes.Num()} speed spikes across {Characters.Num()} characters.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
