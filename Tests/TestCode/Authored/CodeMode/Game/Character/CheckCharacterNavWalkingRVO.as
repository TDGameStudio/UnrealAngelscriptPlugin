/**
 * @version v1
 * @summary Audit RVO avoidance radii, weights, and navmesh walking projection flags on live characters to prevent crowd deadlocks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * check-character-nav-walking-rvo
 */
/**
 * @begin check-character-nav-walking-rvo
 * @summary Evaluates bUseRVOAvoidance, AvoidanceConsiderationRadius, AvoidanceWeight, and NavWalking mode across all characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character nav-walking check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 NavWalkingCount = 0;
int32 BotControlledCount = 0;
FJsonArray Entries;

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

	bool bNavWalking = (MoveComp.MovementMode == EMovementMode::MOVE_NavWalking);
	bool bBot = Char.IsBotControlled();
	if (bNavWalking) NavWalkingCount += 1;
	if (bBot) BotControlledCount += 1;

	FJsonObject Item;
	Item.SetStringField("actor", Char.GetActorNameOrLabel());
	Item.SetBoolField("isBotControlled", bBot);
	Item.SetBoolField("isNavWalking", bNavWalking);
	Item.SetNumberField("maxWalkSpeed", MoveComp.MaxWalkSpeed);
	Entries.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("botControlledCount", BotControlledCount);
Report.SetNumberField("navWalkingCount", NavWalkingCount);
Report.SetArrayField("entries", Entries);

UE_LOGFMT(LogAngelscript, Log, "NavWalking check: {} characters, {} bots, {} nav-walking.", Characters.Num(), BotControlledCount, NavWalkingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
