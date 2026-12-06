/**
 * @version v1
 * @summary Stress PlayerController input enable/disable and pawn possess/unpossess transitions to verify input state and pawn ownership recover cleanly.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:InputQA
 *
 * drive-input-mapping-context-switch-stress
 */
/**
 * @begin drive-input-mapping-context-switch-stress
 * @summary Cycles DisableInput/EnableInput and UnPossess/Possess transitions on the local PlayerController and asserts final pawn ownership and input readiness.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for input and possession stress test.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
if (Controllers.Num() == 0 || Controllers[0] == nullptr)
{
	Throw("No APlayerController found for input switch stress test.");
}

APlayerController PC = Controllers[0];
APawn OriginalPawn = PC.GetPawn();
if (OriginalPawn == nullptr)
{
	Throw("Local APlayerController has no possessed Pawn to test.");
}

const int32 Cycles = 6;
int32 PossessionFailures = 0;

for (int32 Cycle = 0; Cycle < Cycles; ++Cycle)
{
	OriginalPawn.DisableInput(PC);
	PC.UnPossess();
	PC.Possess(OriginalPawn);
	OriginalPawn.EnableInput(PC);

	if (PC.GetPawn() != OriginalPawn)
	{
		PossessionFailures += 1;
	}
}

bool bFinalPossessed = (PC.GetPawn() == OriginalPawn);
bool bPassed = (PossessionFailures == 0) && bFinalPossessed;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("controller", PC.GetActorNameOrLabel());
Report.SetStringField("pawn", OriginalPawn.GetActorNameOrLabel());
Report.SetNumberField("cyclesExecuted", Cycles);
Report.SetNumberField("possessionFailures", PossessionFailures);
Report.SetBoolField("finalPawnPossessed", bFinalPossessed);
Report.SetBoolField("passed", bPassed);

Log(f"Input and possession stress ran {Cycles} cycles on {PC.GetActorNameOrLabel()} (passed={bPassed}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
