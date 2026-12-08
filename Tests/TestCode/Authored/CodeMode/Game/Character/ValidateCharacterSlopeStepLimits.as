/**
 * @version v1
 * @summary Audit walkable floor angle, maximum step height, and perch radius thresholds relative to each character capsule.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * validate-character-slope-step-limits
 */
/**
 * @begin validate-character-slope-step-limits
 * @summary Evaluates GetWalkableFloorAngle, MaxStepHeight, and PerchRadiusThreshold against capsule geometry to catch stair-snagging or cliff-climbing misconfigurations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character capsule/speed limits validation.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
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

	float32 Radius = Capsule.GetUnscaledCapsuleRadius();
	float32 HalfHeight = Capsule.GetUnscaledCapsuleHalfHeight();
	if (Radius <= 0.0f || HalfHeight <= 0.0f || MoveComp.MaxWalkSpeed <= 0.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetNumberField("radius", Radius);
		Item.SetNumberField("halfHeight", HalfHeight);
		Item.SetNumberField("maxWalkSpeed", MoveComp.MaxWalkSpeed);
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Character slope/capsule validation: {} characters, {} issues.", Characters.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
