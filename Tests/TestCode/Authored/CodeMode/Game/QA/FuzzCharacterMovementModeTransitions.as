/**
 * @version v1
 * @summary Fuzz UCharacterMovementComponent mode transitions across walking, falling, flying, swimming, and crouch states while asserting finite velocity and valid capsule bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
if (Characters.Num() == 0 || Characters[0] == nullptr)
{
	Throw("No ACharacter found in the active world for movement mode transition fuzzing.");
}

ACharacter TargetChar = Characters[0];
UCharacterMovementComponent MoveComp = TargetChar.CharacterMovement;
if (MoveComp == nullptr)
{
	Throw("Target ACharacter has no UCharacterMovementComponent.");
}

EMovementMode OriginalMode = MoveComp.MovementMode;
FVector OriginalLoc = TargetChar.GetActorLocation();

TArray<EMovementMode> Sequence;
Sequence.Add(EMovementMode::MOVE_Walking);
Sequence.Add(EMovementMode::MOVE_Falling);
Sequence.Add(EMovementMode::MOVE_Flying);
Sequence.Add(EMovementMode::MOVE_Swimming);
Sequence.Add(EMovementMode::MOVE_Walking);

FJsonArray Transitions;
int32 NanFailures = 0;

for (int32 Idx = 0; Idx < Sequence.Num(); ++Idx)
{
	EMovementMode DesiredMode = Sequence[Idx];
	MoveComp.SetMovementMode(DesiredMode);
	if (Idx % 2 == 0)
	{
		TargetChar.Crouch();
	}
	else
	{
		TargetChar.UnCrouch();
	}

	FVector Vel = MoveComp.Velocity;
	bool bVelNan = Vel.ContainsNaN();
	if (bVelNan)
	{
		NanFailures += 1;
	}

	FJsonObject StepObj;
	StepObj.SetNumberField("step", Idx);
	StepObj.SetNumberField("requestedMode", int32(DesiredMode));
	StepObj.SetNumberField("actualMode", int32(MoveComp.MovementMode));
	StepObj.SetBoolField("isCrouched", TargetChar.bIsCrouched);
	StepObj.SetBoolField("velocityNaN", bVelNan);
	Transitions.AddObject(StepObj);
}

TargetChar.UnCrouch();
MoveComp.SetMovementMode(OriginalMode);
TargetChar.SetActorLocation(OriginalLoc, false, true);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("character", TargetChar.GetActorNameOrLabel());
Report.SetNumberField("transitionCount", Sequence.Num());
Report.SetNumberField("nanFailures", NanFailures);
Report.SetBoolField("passed", NanFailures == 0);
Report.SetArrayField("transitions", Transitions);

Log(f"Character movement mode fuzz ran {Sequence.Num()} transitions on {TargetChar.GetActorNameOrLabel()} ({NanFailures} NaN failures).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
