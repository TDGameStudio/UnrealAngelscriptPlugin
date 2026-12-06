/**
 * @version v1
 * @summary Audit ground friction, braking deceleration, and acceleration settings on live characters to detect icy sliding or stiff stop-start feel.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * audit-character-ground-friction-and-braking
 */
/**
 * @begin audit-character-ground-friction-and-braking
 * @summary Inspects GroundFriction, BrakingDecelerationWalking, BrakingFrictionFactor, and MaxAcceleration across all characters and flags out-of-band tuning.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for ground friction and braking audit.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Issues;
float64 SumFriction = 0.0;
int32 ValidCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.CharacterMovement == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	float64 Friction = MoveComp.GroundFriction;
	float64 BrakingDecel = MoveComp.BrakingDecelerationWalking;
	float64 BrakingFactor = MoveComp.BrakingFrictionFactor;
	float64 MaxAccel = MoveComp.MaxAcceleration;
	bool bSeparateBraking = MoveComp.bUseSeparateBrakingFriction;

	SumFriction += Friction;
	ValidCount += 1;

	if (Friction < 0.5 && BrakingDecel < 100.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "UncontrolledLowFrictionSlide");
		Item.SetNumberField("groundFriction", Friction);
		Item.SetNumberField("brakingDecelerationWalking", BrakingDecel);
		Issues.AddObject(Item);
	}

	if (MaxAccel <= 0.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "ZeroOrNegativeMaxAcceleration");
		Item.SetNumberField("maxAcceleration", MaxAccel);
		Issues.AddObject(Item);
	}

	if (bSeparateBraking && MoveComp.BrakingFriction <= 0.0 && BrakingDecel <= 0.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "SeparateBrakingEnabledWithZeroBraking");
		Item.SetNumberField("brakingFrictionFactor", BrakingFactor);
		Issues.AddObject(Item);
	}
}

float64 AvgFriction = ValidCount > 0 ? SumFriction / ValidCount : 0.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedCharacters", ValidCount);
Report.SetNumberField("averageGroundFriction", AvgFriction);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Friction and braking audit scanned {ValidCount} characters (avg friction={AvgFriction}, issues={Issues.Num()}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
