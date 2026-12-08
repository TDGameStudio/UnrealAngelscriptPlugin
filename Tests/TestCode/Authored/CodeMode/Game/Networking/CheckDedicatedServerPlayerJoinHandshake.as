/**
 * @version v1
 * @summary Audit dedicated server player join handshake stages to detect connections stalled between NMT_Hello, NMT_Login, and NMT_Join.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-dedicated-server-player-join-handshake
 */
/**
 * @begin check-dedicated-server-player-join-handshake
 * @summary Inspect UNetConnection login handshake state and elapsed pre-join wait time on server worlds to catch stuck client logins.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for player join handshake audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is required for handshake diagnostics.");
}

const float32 StalledLoginSeconds = 10.0f;
TArray<FPlayerHandshakeStage> Handshakes = NetDebug::GetClientHandshakeStages(NetDriver);

int32 FullyJoinedCount = 0;
int32 InProgressCount = 0;
int32 StalledCount = 0;
FJsonArray StalledConnections;

for (int32 HIdx = 0; HIdx < Handshakes.Num(); ++HIdx)
{
	FPlayerHandshakeStage Stage = Handshakes[HIdx];
	if (Stage.bHasCompletedJoin)
	{
		FullyJoinedCount += 1;
		continue;
	}

	InProgressCount += 1;
	if (Stage.SecondsInCurrentStage >= StalledLoginSeconds)
	{
		StalledCount += 1;
		FJsonObject Item;
		Item.SetStringField("remoteAddr", Stage.RemoteAddress);
		Item.SetStringField("handshakeStage", Stage.CurrentStageName);
		Item.SetNumberField("secondsInStage", Stage.SecondsInCurrentStage);
		Item.SetStringField("requestedMap", Stage.RequestedMapName);
		Item.SetBoolField("awaitingUniqueIdValidation", Stage.bAwaitingPreLoginAsync);
		StalledConnections.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalConnections", Handshakes.Num());
Report.SetNumberField("fullyJoinedCount", FullyJoinedCount);
Report.SetNumberField("inProgressLoginCount", InProgressCount);
Report.SetNumberField("stalledLoginCount", StalledCount);
Report.SetArrayField("stalledConnections", StalledConnections);

UE_LOGFMT(LogAngelscript, Log, "Server login handshakes: {} joined, {} in-progress, {} stalled > {}s.", FullyJoinedCount, InProgressCount, StalledCount, StalledLoginSeconds);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
