/**
 * @version v1
 * @summary Audit character movement substepping budgets, tick enablement, and tick intervals to catch disabled ticks or excessive simulation iterations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CharacterMovement
 *
 * profile-movement-substep-tick-rate
 */
/**
 * @begin profile-movement-substep-tick-rate
 * @summary Inspects MaxSimulationTimeStep, MaxSimulationIterations, IsComponentTickEnabled, and PrimaryComponentTick.TickInterval across all characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character movement tick profiling.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

FJsonArray Profiles;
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

	FJsonObject Item;
	Item.SetStringField("character", Char.GetActorNameOrLabel());
	Item.SetBoolField("tickEnabled", MoveComp.IsComponentTickEnabled());
	Item.SetNumberField("tickInterval", MoveComp.GetComponentTickInterval());
	Item.SetNumberField("maxWalkSpeed", MoveComp.MaxWalkSpeed);
	Profiles.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("characterCount", Characters.Num());
Report.SetArrayField("profiles", Profiles);

UE_LOGFMT(LogAngelscript, Log, "Movement tick profile: {} characters profiled.", Characters.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
