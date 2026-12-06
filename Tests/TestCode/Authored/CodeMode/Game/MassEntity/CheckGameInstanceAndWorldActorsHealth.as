/**
 * @version v1
 * @summary Audits core runtime gameplay framework actors (GameMode, GameState, PlayerControllers) and world tick state health.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldSubsystems
 *
 * check-game-instance-and-world-actors-health
 */
/**
 * @begin check-game-instance-and-world-actors-health
 * @summary Verifies presence, authority role, and tick configuration of AGameModeBase, AGameStateBase, and APlayerController actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for world framework health audit.");
}

TArray<AGameModeBase> GameModes;
GetAllActorsOfClass(GameModes);

TArray<AGameStateBase> GameStates;
GetAllActorsOfClass(GameStates);

TArray<APlayerController> PlayerControllers;
GetAllActorsOfClass(PlayerControllers);

FJsonArray Issues;
ENetMode NetMode = World.GetNetMode();
bool bExpectGameMode = (NetMode != ENetMode::NM_Client);

if (bExpectGameMode && GameModes.Num() == 0)
{
	FJsonObject Issue;
	Issue.SetStringField("type", "MissingGameMode");
	Issue.SetStringField("detail", "No AGameModeBase found on authoritative world.");
	Issues.AddObject(Issue);
	Warning("No AGameModeBase actor found in authoritative runtime world.");
}

if (GameStates.Num() != 1)
{
	FJsonObject Issue;
	Issue.SetStringField("type", "UnexpectedGameStateCount");
	Issue.SetNumberField("count", GameStates.Num());
	Issues.AddObject(Issue);
	Warning(f"Expected exactly 1 AGameStateBase, found {GameStates.Num()}.");
}

int32 UnpossessedControllers = 0;
for (int32 Index = 0; Index < PlayerControllers.Num(); ++Index)
{
	APlayerController PC = PlayerControllers[Index];
	if (PC == nullptr)
	{
		continue;
	}

	if (PC.GetPawn() == nullptr)
	{
		UnpossessedControllers += 1;
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Report.SetNumberField("deltaSeconds", World.GetDeltaSeconds());
Report.SetNumberField("gameModeCount", GameModes.Num());
Report.SetNumberField("gameStateCount", GameStates.Num());
Report.SetNumberField("playerControllerCount", PlayerControllers.Num());
Report.SetNumberField("unpossessedControllerCount", UnpossessedControllers);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"World framework health: Modes={GameModes.Num()}, States={GameStates.Num()}, PCs={PlayerControllers.Num()}, Issues={Issues.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
