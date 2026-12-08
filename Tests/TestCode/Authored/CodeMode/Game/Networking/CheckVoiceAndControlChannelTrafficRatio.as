/**
 * @version v1
 * @summary Categorize UNetConnection open channels by channel type to compare Control, Actor, and Voice channel counts and traffic.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-voice-and-control-channel-traffic-ratio
 */
/**
 * @begin check-voice-and-control-channel-traffic-ratio
 * @summary Tally open channels by ChName across all active UNetConnections and compute queued reliable bunch ratios per channel category.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for channel traffic ratio audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TMap<FString, int32> ChannelCountByType;
TMap<FString, int32> OutRecBunchesByType;
int32 TotalOpenChannels = 0;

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
		UChannel Channel = Conn.OpenChannels[ChIdx];
		if (Channel == nullptr)
		{
			continue;
		}

		TotalOpenChannels += 1;
		FString TypeName = Channel.ChName.ToString();

		int32 PrevCount = 0;
		if (ChannelCountByType.Find(TypeName, PrevCount))
		{
			ChannelCountByType[TypeName] = PrevCount + 1;
		}
		else
		{
			ChannelCountByType.Add(TypeName, 1);
		}

		int32 PrevBunches = 0;
		if (OutRecBunchesByType.Find(TypeName, PrevBunches))
		{
			OutRecBunchesByType[TypeName] = PrevBunches + Channel.NumOutRec;
		}
		else
		{
			OutRecBunchesByType.Add(TypeName, Channel.NumOutRec);
		}
	}
}

FJsonObject ChannelCountsJson;
for (auto& __Pair : ChannelCountByType)
{
	auto ChannelType = __Pair.Key;
	auto Count = __Pair.Value;
	ChannelCountsJson.SetNumberField(ChannelType, Count);
}

FJsonObject OutRecJson;
for (auto& __Pair : OutRecBunchesByType)
{
	auto ChannelType = __Pair.Key;
	auto Bunches = __Pair.Value;
	OutRecJson.SetNumberField(ChannelType, Bunches);
}

FJsonObject Report;
Report.SetNumberField("clientCount", Clients.Num());
Report.SetNumberField("totalOpenChannels", TotalOpenChannels);
Report.SetObjectField("channelCountsByType", ChannelCountsJson);
Report.SetObjectField("queuedReliableBunchesByType", OutRecJson);

UE_LOGFMT(LogAngelscript, Log, "Channel category audit scanned {} open channels across {} connections.", TotalOpenChannels, Clients.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
