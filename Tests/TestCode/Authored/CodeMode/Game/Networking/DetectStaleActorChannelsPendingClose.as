/**
 * @version v1
 * @summary Detect stale or broken UActorChannels stuck in Closing state or holding a null Actor pointer.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-stale-actor-channels-pending-close
 */
/**
 * @begin detect-stale-actor-channels-pending-close
 * @summary Scan UNetConnection OpenChannels for UActorChannels that are Broken, Closing, or orphaned with Actor == nullptr.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for stale actor channel detection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

int32 ClosingCount = 0;
int32 BrokenCount = 0;
int32 NullActorChannelCount = 0;
FJsonArray StaleChannels;

TArray<UNetConnection> Clients = NetDriver.ClientConnections;
for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	for (int32 ChIdx = 0; ChIdx < Conn.OpenChannels.Num(); ++ChIdx)
	{
		UActorChannel ActorChan = Cast<UActorChannel>(Conn.OpenChannels[ChIdx]);
		if (ActorChan == nullptr)
		{
			continue;
		}

		bool bClosing = ActorChan.Closing;
		bool bBroken = ActorChan.Broken;
		bool bNullActor = (ActorChan.Actor == nullptr);

		if (bClosing)
		{
			ClosingCount += 1;
		}
		if (bBroken)
		{
			BrokenCount += 1;
		}
		if (bNullActor)
		{
			NullActorChannelCount += 1;
		}

		if (bClosing || bBroken || bNullActor)
		{
			FJsonObject Item;
			Item.SetStringField("connection", Conn.LowLevelDescribe());
			Item.SetNumberField("channelIndex", ActorChan.ChIndex);
			Item.SetBoolField("closing", bClosing);
			Item.SetBoolField("broken", bBroken);
			Item.SetBoolField("nullActor", bNullActor);
			Item.SetNumberField("numOutRec", ActorChan.NumOutRec);
			StaleChannels.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("closingCount", ClosingCount);
Report.SetNumberField("brokenCount", BrokenCount);
Report.SetNumberField("nullActorChannelCount", NullActorChannelCount);
Report.SetArrayField("staleChannels", StaleChannels);

UE_LOGFMT(LogAngelscript, Log, "Stale ActorChannel scan: Closing={}, Broken={}, NullActor={}.", ClosingCount, BrokenCount, NullActorChannelCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
