/**
 * @version v1
 * @summary Inspect FObjectReplicator FRepLayout property counts and shadow-state memory footprint by actor class.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-object-rep-changed-property-footprint
 */
/**
 * @begin inspect-object-rep-changed-property-footprint
 * @summary Query FObjectReplicator shadow-state sizes and replicated property counts across active actor channels to rank class overhead.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for FObjectReplicator property footprint inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TMap<FString, int32> ShadowBytesByClass;
TMap<FString, int32> InstanceCountByClass;
int32 TotalShadowBytes = 0;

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

		FReplicatorFootprintStats Stats = NetDebug::GetActorChannelReplicatorFootprint(ActorChan);
		FString ClassName = ActorChan.Actor.GetClass().GetName().ToString();
		TotalShadowBytes += Stats.ShadowStateBytes;

		int32 PrevBytes = 0;
		if (ShadowBytesByClass.Find(ClassName, PrevBytes))
		{
			ShadowBytesByClass[ClassName] = PrevBytes + Stats.ShadowStateBytes;
		}
		else
		{
			ShadowBytesByClass.Add(ClassName, Stats.ShadowStateBytes);
		}

		int32 PrevCount = 0;
		if (InstanceCountByClass.Find(ClassName, PrevCount))
		{
			InstanceCountByClass[ClassName] = PrevCount + 1;
		}
		else
		{
			InstanceCountByClass.Add(ClassName, 1);
		}
	}
}

FJsonArray ClassBreakdown;
for (auto& __Pair : ShadowBytesByClass)
{
	auto ClassName = __Pair.Key;
	auto TotalBytes = __Pair.Value;
	int32 Instances = 1;
	InstanceCountByClass.Find(ClassName, Instances);

	FJsonObject Row;
	Row.SetStringField("class", ClassName);
	Row.SetNumberField("channelInstances", Instances);
	Row.SetNumberField("totalShadowBytes", TotalBytes);
	Row.SetNumberField("avgShadowBytes", Instances > 0 ? (TotalBytes / Instances) : 0);
	ClassBreakdown.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("totalShadowStateBytes", TotalShadowBytes);
Report.SetArrayField("classBreakdown", ClassBreakdown);

UE_LOGFMT(LogAngelscript, Log, "FObjectReplicator shadow-state footprint: {} bytes across {} actor classes.", TotalShadowBytes, ClassBreakdown.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
