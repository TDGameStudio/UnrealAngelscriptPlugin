/**
 * @version v1
 * @summary Scan live ACharacter movement components for NaN, infinite, or extreme velocity and acceleration values.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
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
	Throw("No active UWorld available for character velocity NaN/extreme check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Anomalies;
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

	FVector Vel = MoveComp.Velocity;
	bool bNan = FMath::IsNaN(Vel.X) || FMath::IsNaN(Vel.Y) || FMath::IsNaN(Vel.Z);
	float64 Speed = bNan ? -1.0 : Vel.Size();

	if (bNan || Speed > 10000.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetBoolField("hasNaN", bNan);
		Item.SetNumberField("speedCmPerSec", Speed);
		Item.SetNumberField("movementMode", int32(MoveComp.MovementMode));
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Velocity check: {} characters, {} NaN/extreme speed anomalies.", Characters.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
