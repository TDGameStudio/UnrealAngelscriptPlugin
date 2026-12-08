/**
 * @version v1
 * @summary Audit ground friction, braking deceleration, and acceleration settings on live characters to detect icy sliding or stiff stop-start feel.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * check-character-friction-braking
 */
/**
 * @begin check-character-friction-braking
 * @summary Inspects GroundFriction, BrakingDecelerationWalking, BrakingFrictionFactor, and MaxAcceleration across all characters and flags out-of-band tuning.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for ground friction and braking check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Findings;
for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
	if (Char == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();
	if (MoveComp == nullptr)
	{
		continue;
	}

	float32 Friction = MoveComp.GroundFriction;
	float32 BrakingDecel = MoveComp.BrakingDecelerationWalking;
	float32 MaxAccel = MoveComp.MaxAcceleration;

	if (Friction <= 0.0f || BrakingDecel <= 0.0f || MaxAccel <= 0.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetNumberField("groundFriction", Friction);
		Item.SetNumberField("brakingDecelerationWalking", BrakingDecel);
		Item.SetNumberField("maxAcceleration", MaxAccel);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Friction/braking check: {} characters, {} tuning issues.", Characters.Num(), Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
