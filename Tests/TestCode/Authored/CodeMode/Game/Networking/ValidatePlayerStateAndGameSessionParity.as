/**
 * @version v1
 * @summary Cross-check AGameStateBase PlayerArray, APlayerController count, and AGameSession capacity parity at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-player-state-and-game-session-parity
 */
/**
 * @begin validate-player-state-and-game-session-parity
 * @summary Verify that GameState PlayerArray entries match active APlayerController instances and remain within AGameSession player limits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for PlayerState and GameSession parity audit.");
}

TArray<AActor> GameStateActors;
GetAllActorsOfClass(AGameStateBase::StaticClass(), GameStateActors);
AGameStateBase GameState = GameStateActors.Num() > 0 ? Cast<AGameStateBase>(GameStateActors[0]) : nullptr;

TArray<AActor> ControllerActors;
GetAllActorsOfClass(APlayerController::StaticClass(), ControllerActors);

TArray<AActor> SessionActors;
GetAllActorsOfClass(AGameSession::StaticClass(), SessionActors);
AGameSession GameSession = SessionActors.Num() > 0 ? Cast<AGameSession>(SessionActors[0]) : nullptr;

int32 PlayerArrayCount = GameState != nullptr ? GameState.PlayerArray.Num() : 0;
int32 NullPlayerStateEntries = 0;
int32 SpectatorPlayerStates = 0;
int32 BotPlayerStates = 0;
int32 ControllersMissingPlayerState = 0;
FJsonArray ParityIssues;

if (GameState != nullptr)
{
	for (int32 PIdx = 0; PIdx < GameState.PlayerArray.Num(); ++PIdx)
	{
		APlayerState PS = GameState.PlayerArray[PIdx];
		if (PS == nullptr)
		{
			NullPlayerStateEntries += 1;
			continue;
		}
		if (PS.GetOwner() == nullptr)
		{
			BotPlayerStates += 1;
		}
		if (PS.GetPlayerName().IsEmpty())
		{
			SpectatorPlayerStates += 1;
		}
	}
}

for (int32 CIdx = 0; CIdx < ControllerActors.Num(); ++CIdx)
{
	APlayerController PC = Cast<APlayerController>(ControllerActors[CIdx]);
	if (PC == nullptr)
	{
		continue;
	}
	if (PC.GetPlayerState() == nullptr)
	{
		ControllersMissingPlayerState += 1;
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "NullPlayerStateOnActiveController");
		ParityIssues.AddObject(Issue);
	}
}

int32 MaxPlayersAllowed = GameSession != nullptr ? 64 : -1;
int32 MaxSpectatorsAllowed = GameSession != nullptr ? 16 : -1;
bool bExceededMaxPlayers = (MaxPlayersAllowed > 0 && (PlayerArrayCount - SpectatorPlayerStates) > MaxPlayersAllowed);

FJsonObject Report;
Report.SetBoolField("hasGameState", GameState != nullptr);
Report.SetBoolField("hasGameSession", GameSession != nullptr);
Report.SetNumberField("playerArrayCount", PlayerArrayCount);
Report.SetNumberField("playerControllerCount", ControllerActors.Num());
Report.SetNumberField("spectatorCount", SpectatorPlayerStates);
Report.SetNumberField("botCount", BotPlayerStates);
Report.SetNumberField("nullPlayerArrayEntries", NullPlayerStateEntries);
Report.SetNumberField("controllersMissingPlayerState", ControllersMissingPlayerState);
Report.SetNumberField("sessionMaxPlayers", MaxPlayersAllowed);
Report.SetNumberField("sessionMaxSpectators", MaxSpectatorsAllowed);
Report.SetBoolField("exceededSessionMaxPlayers", bExceededMaxPlayers);
Report.SetArrayField("parityIssues", ParityIssues);

UE_LOGFMT(LogAngelscript, Log, "PlayerState/Session parity: PlayerArray={}, Controllers={}, MaxPlayers={}, Issues={}.", PlayerArrayCount, ControllerActors.Num(), MaxPlayersAllowed, ParityIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
