/**
 * @version v1
 * @summary Audit open UActorChannels across UNetConnections to inspect dormancy transitions and detect channels stuck in PendingDormancy.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-open-actor-channels-dormancy-states
 */
/**
 * @begin inspect-open-actor-channels-dormancy-states
 * @summary Walk every UActorChannel on active UNetConnections and tally awake, dormant, pending-dormancy, and temporary channels.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for UActorChannel dormancy audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

int32 TotalActorChannels = 0;
int32 DormantChannels = 0;
int32 PendingDormancyChannels = 0;
int32 TemporaryChannels = 0;
FJsonArray StuckPendingSamples;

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

		TotalActorChannels += 1;
		if (ActorChan.Dormant)
		{
			DormantChannels += 1;
		}
		if (ActorChan.bPendingDormancy)
		{
			PendingDormancyChannels += 1;
			if (StuckPendingSamples.Num() < 32)
			{
				FJsonObject Item;
				Item.SetStringField("connection", Conn.LowLevelDescribe());
				Item.SetStringField("actor", ActorChan.Actor != nullptr ? ActorChan.Actor.GetActorNameOrLabel() : "nullptr");
				Item.SetNumberField("relevantTime", ActorChan.RelevantTime);
				Item.SetNumberField("numOutRec", ActorChan.NumOutRec);
				StuckPendingSamples.AddObject(Item);
			}
		}
		if (ActorChan.OpenTemporary)
		{
			TemporaryChannels += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalActorChannels", TotalActorChannels);
Report.SetNumberField("dormantChannels", DormantChannels);
Report.SetNumberField("pendingDormancyChannels", PendingDormancyChannels);
Report.SetNumberField("temporaryChannels", TemporaryChannels);
Report.SetArrayField("pendingDormancySamples", StuckPendingSamples);

UE_LOGFMT(LogAngelscript, Log, "ActorChannel dormancy audit: {} channels (Dormant={}, Pending={}, Temp={}).", TotalActorChannels, DormantChannels, PendingDormancyChannels, TemporaryChannels);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
