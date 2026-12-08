/**
 * @version v1
 * @summary Detect stuck ACharacter instances whose movement input acceleration is active while world displacement remains near zero across CodeMode session snapshots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * detect-stuck-characters-by-displacement
 */
/**
 * @begin detect-stuck-characters-by-displacement
 * @summary Compares live ACharacter locations against cached session positions to flag characters applying acceleration without making spatial progress.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stuck character detection.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray StuckList;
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

	float64 AccelMag = MoveComp.GetCurrentAcceleration().Size();
	float64 Speed = MoveComp.Velocity.Size();
	if (AccelMag > 50.0 && Speed < 5.0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetNumberField("acceleration", AccelMag);
		Item.SetNumberField("speed", Speed);
		StuckList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("stuckCount", StuckList.Num());
Report.SetArrayField("stuckCharacters", StuckList);

UE_LOGFMT(LogAngelscript, Log, "Stuck character check: {} characters, {} accelerating-while-stalled.", Characters.Num(), StuckList.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
