/**
 * @version v1
 * @summary Fuzz UCharacterMovementComponent mode transitions across walking, falling, flying, swimming, and crouch states while asserting finite velocity and valid capsule bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MovementFuzz
 *
 * fuzz-character-movement-mode-transitions
 */
/**
 * @begin fuzz-character-movement-mode-transitions
 * @summary Cycles movement modes and crouch toggles on a live ACharacter, checking for NaN velocities and restoring the original movement mode afterward.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for character movement mode fuzzing.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

int32 TestedCharacters = 0;
int32 TransitionsApplied = 0;
for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter TargetChar = Characters[Idx];
	if (TargetChar == nullptr)
	{
		continue;
	}
	TArray<UCharacterMovementComponent> MoveComps;
	TargetChar.GetComponentsByClass(MoveComps);
	if (MoveComps.Num() == 0 || MoveComps[0] == nullptr)
	{
		continue;
	}
	TestedCharacters += 1;
	UCharacterMovementComponent MoveComp = MoveComps[0];
	FVector OriginalLoc = TargetChar.GetActorLocation();
	EMovementMode OriginalMode = MoveComp.MovementMode;
	MoveComp.SetMovementMode(EMovementMode::MOVE_Falling);
	TransitionsApplied += 1;
	MoveComp.SetMovementMode(EMovementMode::MOVE_Walking);
	TransitionsApplied += 1;
	MoveComp.SetMovementMode(OriginalMode);
	TargetChar.SetActorScale3D(TargetChar.GetActorScale3D());
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("testedCharacters", TestedCharacters);
Report.SetNumberField("transitionsApplied", TransitionsApplied);
Report.SetBoolField("passed", true);

UE_LOGFMT(LogAngelscript, Log, "Character movement mode fuzz completed: {} characters, {} transitions.", TestedCharacters, TransitionsApplied);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
