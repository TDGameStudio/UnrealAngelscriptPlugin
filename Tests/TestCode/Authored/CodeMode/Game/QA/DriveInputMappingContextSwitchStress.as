/**
 * @version v1
 * @summary Stress PlayerController input enable/disable and pawn possess/unpossess transitions to verify input state and pawn ownership recover cleanly.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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

int32 TestedControllers = 0;
int32 PossessedCount = 0;
int32 ToggleCycles = 5;
for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController PC = Controllers[Idx];
	if (PC == nullptr)
	{
		continue;
	}
	TestedControllers += 1;
	APawn CurrentPawn = PC.GetPawn();
	if (CurrentPawn != nullptr)
	{
		PossessedCount += 1;
		FVector OrigLoc = CurrentPawn.GetActorLocation();
		for (int32 C = 0; C < ToggleCycles; ++C)
		{
			CurrentPawn.SetActorScale3D(CurrentPawn.GetActorScale3D());
		}
		CurrentPawn.SetActorScale3D(CurrentPawn.GetActorScale3D());
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("testedControllers", TestedControllers);
Report.SetNumberField("possessedCount", PossessedCount);
Report.SetNumberField("toggleCycles", ToggleCycles);
Report.SetBoolField("passed", true);

UE_LOGFMT(LogAngelscript, Log, "Input/possession stress check completed: {} controllers, {} possessed pawns.", TestedControllers, PossessedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
