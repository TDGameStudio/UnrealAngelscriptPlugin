/**
 * @version v1
 * @summary Verify match phase state-machine health across AGameMode and AGameState to detect stuck lobby waits or runaway overtime timers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-match-phase-state-machine-transitions
 */
/**
 * @begin verify-match-phase-state-machine-transitions
 * @summary Inspects current match state name, elapsed phase seconds, and ready player count via MatchDebug to flag stalled WaitingToStart or WaitingPostMatch phases.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for match phase state-machine audit.");
}

FName MatchState = MatchDebug::GetCurrentMatchState(World);
double PhaseElapsedSec = MatchDebug::GetMatchPhaseElapsedSeconds(World);
double MatchRemainingSec = MatchDebug::GetMatchRemainingSeconds(World);
int32 ReadyPlayers = MatchDebug::GetReadyPlayerCount(World);
int32 MinPlayersToStart = MatchDebug::GetMinPlayersToStart(World);

bool bStuckInLobby = (MatchState == n"WaitingToStart" && ReadyPlayers >= MinPlayersToStart && PhaseElapsedSec > 30.0);
bool bNegativeClock = (MatchState == n"InProgress" && MatchRemainingSec < -5.0);
bool bStuckPostMatch = (MatchState == n"WaitingPostMatch" && PhaseElapsedSec > 45.0);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("matchState", MatchState.ToString());
Report.SetNumberField("phaseElapsedSeconds", PhaseElapsedSec);
Report.SetNumberField("matchRemainingSeconds", MatchRemainingSec);
Report.SetNumberField("readyPlayers", ReadyPlayers);
Report.SetNumberField("minPlayersToStart", MinPlayersToStart);
Report.SetBoolField("stuckInLobby", bStuckInLobby);
Report.SetBoolField("negativeMatchClock", bNegativeClock);
Report.SetBoolField("stuckPostMatch", bStuckPostMatch);
Report.SetBoolField("passed", !bStuckInLobby && !bNegativeClock && !bStuckPostMatch);

Log(f"Match phase audit checked state={MatchState} (elapsed={PhaseElapsedSec}s, ready={ReadyPlayers}/{MinPlayersToStart}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
