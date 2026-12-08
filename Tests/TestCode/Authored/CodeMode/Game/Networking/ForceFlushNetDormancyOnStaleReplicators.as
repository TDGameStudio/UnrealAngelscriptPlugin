/**
 * @version v1
 * @summary Flush net dormancy on tagged actors whose UActorChannels remain dormant despite pending gameplay state updates.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * force-flush-net-dormancy-on-stale-replicators
 */
/**
 * @begin force-flush-net-dormancy-on-stale-replicators
 * @summary Find actors tagged NeedsNetFlush that have dormant UActorChannels and invoke FlushNetDormancy to force immediate replication.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for net dormancy flush operation.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(FName("NeedsNetFlush"), TaggedActors);

int32 FlushedActorCount = 0;
int32 DormantChannelsWoken = 0;
FJsonArray FlushedActors;

for (int32 Index = 0; Index < TaggedActors.Num(); ++Index)
{
	AActor Actor = TaggedActors[Index];
	if (Actor == nullptr || !Actor.GetIsReplicated())
	{
		continue;
	}

	int32 DormantBefore = 0;
	for (int32 ConnIdx = 0; ConnIdx < NetDriver.ClientConnections.Num(); ++ConnIdx)
	{
		UNetConnection Conn = NetDriver.ClientConnections[ConnIdx];
		if (Conn == nullptr)
		{
			continue;
		}

		UActorChannel Chan = Conn.FindActorChannelRef(Actor);
		if (Chan != nullptr && (Chan.Dormant || Chan.bPendingDormancy))
		{
			DormantBefore += 1;
		}
	}

	if (DormantBefore > 0)
	{
		Actor.FlushNetDormancy();
		FlushedActorCount += 1;
		DormantChannelsWoken += DormantBefore;

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("dormantChannelsWoken", DormantBefore);
		FlushedActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("taggedActors", TaggedActors.Num());
Report.SetNumberField("flushedActorCount", FlushedActorCount);
Report.SetNumberField("dormantChannelsWoken", DormantChannelsWoken);
Report.SetArrayField("flushedActors", FlushedActors);

UE_LOGFMT(LogAngelscript, Log, "Flushed net dormancy on {} actors, waking {} dormant UActorChannels.", FlushedActorCount, DormantChannelsWoken);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
