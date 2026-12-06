/**
 * @version v1
 * @summary Inspect live GameInstance and local player controller bindings while persisting cross-run QA telemetry counters in CodeMode session storage.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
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
	RunCount = String::Conv_StringToInt(PrevVal) + 1;
}
CodeMode::SessionSet(RunKey, f"{RunCount}");
CodeMode::SessionSet("QA.SessionTelemetry.LastWorld", World.GetName());

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("hasGameInstance", GameInst != nullptr);
Report.SetStringField("gameInstanceClass", GameInst != nullptr ? GameInst.GetClass().GetName() : "None");
Report.SetNumberField("controllerCount", Controllers.Num());
Report.SetNumberField("localControllerCount", LocalControllerCount);
Report.SetNumberField("possessedPawnCount", PossessedPawnCount);
Report.SetNumberField("sessionProbeCount", RunCount);

Log(f"GameInstance session telemetry run #{RunCount}: {LocalControllerCount} local controllers, {PossessedPawnCount} possessed pawns.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
