/**
 * @version v1
 * @summary Inspect recent UNetConnection disconnect reasons and verify clean teardown of PlayerController, Pawn, and actor channels.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-client-disconnect-reason-and-cleanup
 */
/**
 * @begin check-client-disconnect-reason-and-cleanup
 * @summary Query recent ENetCloseResult disconnect logs and lingering post-disconnect channel or pawn cleanup states on a dedicated server.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for client disconnect reason and cleanup audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("No active UNetDriver found.");
}

TArray<FClientDisconnectRecord> Disconnects = NetDebug::GetRecentClientDisconnects(NetDriver);

TMap<FString, int32> ReasonCounts;
int32 IncompleteCleanupCount = 0;
FJsonArray LingeringTeardowns;

for (int32 DIdx = 0; DIdx < Disconnects.Num(); ++DIdx)
{
	FClientDisconnectRecord Rec = Disconnects[DIdx];
	int32 Prev = ReasonCounts.Contains(Rec.CloseReasonName) ? ReasonCounts[Rec.CloseReasonName] : 0;
	ReasonCounts.Add(Rec.CloseReasonName, Prev + 1);

	if (Rec.bControllerStillAlive || Rec.bPawnStillAlive || Rec.LingeringOpenChannels > 0)
	{
		IncompleteCleanupCount += 1;
		FJsonObject Item;
		Item.SetStringField("remoteAddr", Rec.RemoteAddress);
		Item.SetStringField("closeReason", Rec.CloseReasonName);
		Item.SetNumberField("secondsSinceDisconnect", Rec.SecondsSinceDisconnect);
		Item.SetBoolField("controllerStillAlive", Rec.bControllerStillAlive);
		Item.SetBoolField("pawnStillAlive", Rec.bPawnStillAlive);
		Item.SetNumberField("lingeringOpenChannels", Rec.LingeringOpenChannels);
		LingeringTeardowns.AddObject(Item);
	}
}

FJsonObject ReasonBreakdown;
for (auto& __Pair : ReasonCounts)
{
	auto Reason = __Pair.Key;
	auto Cnt = __Pair.Value;
	ReasonBreakdown.SetNumberField(Reason, Cnt);
}

FJsonObject Report;
Report.SetNumberField("recentDisconnectCount", Disconnects.Num());
Report.SetNumberField("incompleteCleanupCount", IncompleteCleanupCount);
Report.SetObjectField("disconnectReasons", ReasonBreakdown);
Report.SetArrayField("lingeringTeardowns", LingeringTeardowns);

UE_LOGFMT(LogAngelscript, Log, "Disconnect cleanup: {} recent disconnects, {} with lingering controllers, pawns, or open channels.", Disconnects.Num(), IncompleteCleanupCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
