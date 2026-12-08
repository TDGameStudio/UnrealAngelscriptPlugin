/**
 * @version v1
 * @summary Audit per-UActorChannel reliable bunch queue depths to pinpoint actor classes spamming reliable RPCs.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-actor-channel-rel-bunch-queue-depth
 */
/**
 * @begin inspect-actor-channel-rel-bunch-queue-depth
 * @summary Inspect NumOutRec and NumInRec on every UActorChannel and aggregate reliable bunch backlog by actor class.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for reliable bunch queue depth audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const int32 WarningQueueDepth = 32;
TMap<FString, int32> OutRecByClass;
int32 MaxOutRec = 0;
FJsonArray DeepQueues;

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

		int32 OutRec = ActorChan.NumOutRec;
		int32 InRec = ActorChan.NumInRec;
		FString ClassName = ActorChan.Actor.GetClass().GetName().ToString();

		int32 Prev = 0;
		if (OutRecByClass.Find(ClassName, Prev))
		{
			OutRecByClass[ClassName] = Prev + OutRec;
		}
		else
		{
			OutRecByClass.Add(ClassName, OutRec);
		}

		if (OutRec > MaxOutRec)
		{
			MaxOutRec = OutRec;
		}

		if (OutRec >= WarningQueueDepth || InRec >= WarningQueueDepth)
		{
			FJsonObject Item;
			Item.SetStringField("actor", ActorChan.Actor.GetActorNameOrLabel());
			Item.SetStringField("class", ClassName);
			Item.SetStringField("connection", Conn.LowLevelDescribe());
			Item.SetNumberField("numOutRec", OutRec);
			Item.SetNumberField("numInRec", InRec);
			DeepQueues.AddObject(Item);
		}
	}
}

FJsonObject ClassBacklog;
for (auto& __Pair : OutRecByClass)
{
	auto ClassName = __Pair.Key;
	auto TotalOutRec = __Pair.Value;
	ClassBacklog.SetNumberField(ClassName, TotalOutRec);
}

FJsonObject Report;
Report.SetNumberField("maxOutRecOnChannel", MaxOutRec);
Report.SetNumberField("deepQueueCount", DeepQueues.Num());
Report.SetObjectField("outRecByClass", ClassBacklog);
Report.SetArrayField("deepQueues", DeepQueues);

UE_LOGFMT(LogAngelscript, Log, "Reliable bunch queue audit: peak NumOutRec={}, {} channels >= {} queued bunches.", MaxOutRec, DeepQueues.Num(), WarningQueueDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
