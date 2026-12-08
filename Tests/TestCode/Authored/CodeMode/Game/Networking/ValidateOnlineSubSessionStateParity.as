/**
 * @version v1
 * @summary Inspect OnlineSubsystem IOnlineSession state, open slot counts, and registered player parity with live GameState.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-online-sub-session-state-parity
 */
/**
 * @begin validate-online-sub-session-state-parity
 * @summary Query FNamedOnlineSession states and registered player lists from OnlineSubsystem and compare against AGameStateBase PlayerArray.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for OnlineSubsystem session parity audit.");
}

TArray<AActor> GameStateActors;
GetAllActorsOfClass(AGameStateBase::StaticClass(), GameStateActors);
int32 LiveGameStatePlayers = 0;
if (GameStateActors.Num() > 0)
{
	AGameStateBase GS = Cast<AGameStateBase>(GameStateActors[0]);
	if (GS != nullptr)
	{
		LiveGameStatePlayers = GS.PlayerArray.Num();
	}
}

TArray<FOnlineSessionSnapshot> Sessions = NetDebug::GetOnlineSessionSnapshots(World);

int32 ParityMismatchCount = 0;
FJsonArray SessionReports;

for (int32 SIdx = 0; SIdx < Sessions.Num(); ++SIdx)
{
	FOnlineSessionSnapshot Sess = Sessions[SIdx];
	bool bPlayerCountMismatch = (Sess.SessionName == "GameSession" && Sess.RegisteredPlayerCount != LiveGameStatePlayers);
	if (bPlayerCountMismatch)
	{
		ParityMismatchCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("subsystem", Sess.OnlineSubsystemName);
	Item.SetStringField("sessionName", Sess.SessionName);
	Item.SetStringField("sessionState", Sess.SessionStateName);
	Item.SetNumberField("registeredPlayers", Sess.RegisteredPlayerCount);
	Item.SetNumberField("openPublicSlots", Sess.NumOpenPublicConnections);
	Item.SetNumberField("maxPublicSlots", Sess.MaxPublicConnections);
	Item.SetBoolField("allowJoinInProgress", Sess.bAllowJoinInProgress);
	Item.SetBoolField("playerCountMismatchWithGameState", bPlayerCountMismatch);
	SessionReports.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("liveGameStatePlayerCount", LiveGameStatePlayers);
Report.SetNumberField("onlineSessionCount", Sessions.Num());
Report.SetNumberField("parityMismatchCount", ParityMismatchCount);
Report.SetArrayField("sessions", SessionReports);

UE_LOGFMT(LogAngelscript, Log, "OnlineSubsystem sessions: {} active, liveGameStatePlayers={}, mismatches={}.", Sessions.Num(), LiveGameStatePlayers, ParityMismatchCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
