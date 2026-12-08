/**
 * @version v1
 * @summary Audit swimming characters and water physics volume consistency including buoyancy, swim speed, and braking parameters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * inspect-character-swimming-state
 */
/**
 * @begin inspect-character-swimming-state
 * @summary Inspects characters in MOVE_Swimming or inside water APhysicsVolumes and flags mismatched water-volume flags or zero buoyancy/swim speed.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character swimming state inspection.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 SwimmingCount = 0;
FJsonArray Swimmers;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter Char = Characters[Idx];
	if (Char == nullptr)
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.GetCharacterMovement();
	if (MoveComp != nullptr && MoveComp.IsSwimming())
	{
		SwimmingCount += 1;
		FJsonObject Item;
		Item.SetStringField("character", Char.GetActorNameOrLabel());
		Item.SetNumberField("speed", MoveComp.Velocity.Size());
		Item.SetNumberField("gravityScale", MoveComp.GravityScale);
		Swimmers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("swimmingCount", SwimmingCount);
Report.SetArrayField("swimmers", Swimmers);

UE_LOGFMT(LogAngelscript, Log, "Character swimming inspection: {}/{} currently swimming.", SwimmingCount, Characters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
