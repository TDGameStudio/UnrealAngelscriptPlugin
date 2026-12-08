/**
 * @version v1
 * @summary Inspect FObjectReplicator subobject counts inside UActorChannels to detect actors with runaway replicated subobject lists.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-object-replicator-subobject-counts
 */
/**
 * @begin inspect-object-replicator-subobject-counts
 * @summary Count active FObjectReplicator entries per UActorChannel and flag actors replicating more than 16 dynamic subobjects.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for FObjectReplicator subobject inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const int32 HighSubobjectThreshold = 16;
int32 TotalReplicators = 0;
int32 MaxSubobjectsOnChannel = 0;
FJsonArray HeavyChannels;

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
		if (ActorChan == nullptr || ActorChan.Actor == nullptr)
		{
			continue;
		}

		int32 ReplicatorCount = NetDebug::GetChannelReplicatorCount(ActorChan);
		TotalReplicators += ReplicatorCount;

		if (ReplicatorCount > MaxSubobjectsOnChannel)
		{
			MaxSubobjectsOnChannel = ReplicatorCount;
		}

		if (ReplicatorCount >= HighSubobjectThreshold)
		{
			FJsonObject Item;
			Item.SetStringField("actor", ActorChan.Actor.GetActorNameOrLabel());
			Item.SetStringField("class", ActorChan.Actor.GetClass().GetName().ToString());
			Item.SetStringField("connection", Conn.LowLevelDescribe());
			Item.SetNumberField("replicatorCount", ReplicatorCount);
			HeavyChannels.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalObjectReplicators", TotalReplicators);
Report.SetNumberField("maxReplicatorsOnSingleChannel", MaxSubobjectsOnChannel);
Report.SetNumberField("heavyChannelCount", HeavyChannels.Num());
Report.SetArrayField("heavyChannels", HeavyChannels);

UE_LOGFMT(LogAngelscript, Log, "FObjectReplicator audit: {} total replicators, max={}/channel, {} channels >= {}.", TotalReplicators, MaxSubobjectsOnChannel, HeavyChannels.Num(), HighSubobjectThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
