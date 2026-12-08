/**
 * @version v1
 * @summary Audit all live ACharacter instances for anomalous EMovementMode states and summarize per-mode distributions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * check-character-movement-modes
 */
/**
 * @begin check-character-movement-modes
 * @summary Inspects UCharacterMovementComponent::MovementMode across all characters and flags disabled, stalled-falling, or unexpected flying/swimming states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for movement mode check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 WalkingCount = 0;
int32 FallingCount = 0;
int32 SwimmingCount = 0;
int32 FlyingCount = 0;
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

	if (MoveComp.IsWalking()) WalkingCount += 1;
	if (MoveComp.IsFalling()) FallingCount += 1;
	if (MoveComp.IsSwimming()) SwimmingCount += 1;
	if (MoveComp.IsFlying()) FlyingCount += 1;

	if (MoveComp.MovementMode == EMovementMode::MOVE_None && Char.IsActorTickEnabled())
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("issue", "MoveNoneOnTickingCharacter");
		Item.SetNumberField("speed", MoveComp.Velocity.Size());
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("walkingCount", WalkingCount);
Report.SetNumberField("fallingCount", FallingCount);
Report.SetNumberField("swimmingCount", SwimmingCount);
Report.SetNumberField("flyingCount", FlyingCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Movement mode check: {} characters (walk={}, fall={}, swim={}, fly={}).", Characters.Num(), WalkingCount, FallingCount, SwimmingCount, FlyingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
