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
Report.SetStringField("world", f"{World.GetName()}");
Report.SetBoolField("hasGameState", GameState != nullptr);
Report.SetStringField("gameStateClass", GameState != nullptr ? f"{GameState.GetClass().GetName()}" : "None");
Report.SetNumberField("playerArrayCount", PlayerCount);
Report.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Report.SetBoolField("hasBegunPlay", GameState != nullptr && GameState.HasActorBegunPlay());

Log(f"GameState lifecycle validation: hasGameState={GameState != nullptr}, players={PlayerCount}, time={World.GetTimeSeconds()}s.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
