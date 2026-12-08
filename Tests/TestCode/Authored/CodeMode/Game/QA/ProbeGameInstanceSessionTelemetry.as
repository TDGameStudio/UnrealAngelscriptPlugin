/**
 * @version v1
 * @summary Inspect live GameInstance and local player controller bindings while persisting cross-run QA telemetry counters in CodeMode session storage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:TelemetryProbe
 *
 * probe-game-instance-session-telemetry
 */
/**
 * @begin probe-game-instance-session-telemetry
 * @summary Reads UGameInstance state, counts local controllers and possessed pawns, increments persistent CodeMode session run counters, and outputs telemetry JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameInstance session telemetry probe.");
}

UGameInstance GameInst = World.GetGameInstance();
TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 LocalControllerCount = 0;
int32 PossessedPawnCount = 0;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController PC = Controllers[Idx];
	if (PC == nullptr)
	{
		continue;
	}

	if (PC.IsLocalController())
	{
		LocalControllerCount += 1;
	}
	if (PC.GetPawn() != nullptr)
	{
		PossessedPawnCount += 1;
	}
}

FString RunKey = "QA.SessionTelemetry.ProbeCount";
int32 RunCount = 1;
if (CodeMode::SessionHas(RunKey))
{
	FString PrevVal = CodeMode::SessionGet(RunKey);
	FJsonObject ParseObj;
	ParseObj.LoadFromString("{\"v\":" + PrevVal + "}");
	RunCount = int32(ParseObj.GetNumberField("v")) + 1;
}
CodeMode::SessionSet(RunKey, FString::Format("{}", RunCount));
CodeMode::SessionSet("QA.SessionTelemetry.LastWorld", World.GetName().ToString());

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetBoolField("hasGameInstance", GameInst != nullptr);
Report.SetStringField("gameInstanceClass", GameInst != nullptr ? GameInst.GetClass().GetName().ToString() : "None");
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("localControllerCount", LocalControllerCount);
Report.SetNumberField("possessedPawnCount", PossessedPawnCount);
Report.SetNumberField("sessionProbeCount", RunCount);

UE_LOGFMT(LogAngelscript, Log, "GameInstance session telemetry run #{}: {} local controllers, {} possessed pawns.", RunCount, LocalControllerCount, PossessedPawnCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
