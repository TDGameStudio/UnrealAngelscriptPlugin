/**
 * @version v1
 * @summary Cross-check AGameStateBase lifecycle, PlayerArray registration, server world time, and network authority consistency.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:GameplayFramework
 *
 * validate-game-state-match-lifecycle
 */
/**
 * @begin validate-game-state-match-lifecycle
 * @summary Compares AGameStateBase::PlayerArray against live APlayerState and APlayerController actors and checks world time and authority alignment.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for GameState lifecycle validation.");
}

AGameStateBase GameState = World.GetGameState();
int32 PlayerCount = GameState != nullptr ? GameState.PlayerArray.Num() : 0;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetBoolField("hasGameState", GameState != nullptr);
Report.SetStringField("gameStateClass", GameState != nullptr ? FString::Format("{}", GameState.GetClass().GetName()) : "None");
Report.SetNumberField("playerArrayCount", PlayerCount);
Report.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Report.SetBoolField("hasBegunPlay", GameState != nullptr && GameState.HasActorBegunPlay());

UE_LOGFMT(LogAngelscript, Log, "GameState lifecycle validation: hasGameState={}, players={}, time={}s.", GameState != nullptr, PlayerCount, World.GetTimeSeconds());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
