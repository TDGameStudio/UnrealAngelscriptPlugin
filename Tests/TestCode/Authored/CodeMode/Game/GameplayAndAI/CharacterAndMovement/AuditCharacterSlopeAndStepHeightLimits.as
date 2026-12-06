/**
 * @version v1
 * @summary Audit walkable floor angle, maximum step height, and perch radius thresholds relative to each character capsule.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-slope-and-step-height-limits
 */
/**
 * @begin audit-character-slope-and-step-height-limits
 * @summary Evaluates GetWalkableFloorAngle, MaxStepHeight, and PerchRadiusThreshold against capsule geometry to catch stair-snagging or cliff-climbing misconfigurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for slope and step-height audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Violations;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr || Char.CapsuleComponent == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	float64 CapsuleRadius = Char.CapsuleComponent.GetScaledCapsuleRadius();
	float64 CapsuleHalfHeight = Char.CapsuleComponent.GetScaledCapsuleHalfHeight();
	float64 WalkableAngle = MoveComp.GetWalkableFloorAngle();
	float64 MaxStepHeight = MoveComp.MaxStepHeight;
	float64 PerchThreshold = MoveComp.PerchRadiusThreshold;

	if (WalkableAngle < 25.0 || WalkableAngle > 75.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "UnusualWalkableFloorAngle");
		Item.SetNumberField("walkableFloorAngleDeg", WalkableAngle);
		Violations.AddObject(Item);
	}

	if (MaxStepHeight < 10.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "MaxStepHeightTooLowForStairs");
		Item.SetNumberField("maxStepHeightCm", MaxStepHeight);
		Violations.AddObject(Item);
	}
	else if (MaxStepHeight > CapsuleHalfHeight)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "MaxStepHeightExceedsCapsuleHalfHeight");
		Item.SetNumberField("maxStepHeightCm", MaxStepHeight);
		Item.SetNumberField("capsuleHalfHeightCm", CapsuleHalfHeight);
		Violations.AddObject(Item);
	}

	if (PerchThreshold >= CapsuleRadius && CapsuleRadius > 0.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "PerchRadiusExceedsCapsuleRadius");
		Item.SetNumberField("perchRadiusThreshold", PerchThreshold);
		Item.SetNumberField("capsuleRadius", CapsuleRadius);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

Log(f"Slope and step-height audit checked {Characters.Num()} characters ({Violations.Num()} violations).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
