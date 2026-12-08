/**
 * @version v1
 * @summary Measure NetMulticast RPC egress bandwidth multiplied by recipient fanout to catch quadratic server spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-multicast-rpc-bandwidth-fanout
 */
/**
 * @begin profile-multicast-rpc-bandwidth-fanout
 * @summary Profile NetMulticast RPC recipient counts and total fanout kilobytes per second across dedicated server connections.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for multicast RPC fanout audit.");
}

if (World.GetNetMode() == ENetMode::NM_Client)
{
	Throw("Multicast RPC fanout audit must run on a Server or ListenServer world.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("No active UNetDriver found on server world.");
}

const float32 FanoutSpikeKBps = 32.0f;
TArray<FMulticastFanoutMetric> Metrics = NetDebug::GetMulticastRpcFanoutMetrics(NetDriver);

float32 CombinedMulticastKBps = 0.0f;
int32 MaxRecipientsObserved = 0;
FJsonArray HighFanoutRpcs;

for (int32 MIdx = 0; MIdx < Metrics.Num(); ++MIdx)
{
	FMulticastFanoutMetric M = Metrics[MIdx];
	float32 TotalFanoutBytesPerSec = float32(M.AvgPayloadBytes) * M.CallsPerSecond * float32(M.AvgRecipientConnections);
	float32 FanoutKBps = TotalFanoutBytesPerSec / 1024.0f;
	CombinedMulticastKBps += FanoutKBps;

	if (M.MaxRecipientConnections > MaxRecipientsObserved)
	{
		MaxRecipientsObserved = M.MaxRecipientConnections;
	}

	if (FanoutKBps >= FanoutSpikeKBps)
	{
		FJsonObject Item;
		Item.SetStringField("actorClass", M.ActorClassName);
		Item.SetStringField("rpcName", M.FunctionName);
		Item.SetBoolField("isReliable", M.bIsReliable);
		Item.SetNumberField("avgPayloadBytes", M.AvgPayloadBytes);
		Item.SetNumberField("callsPerSec", M.CallsPerSecond);
		Item.SetNumberField("avgRecipients", M.AvgRecipientConnections);
		Item.SetNumberField("fanoutKBps", FanoutKBps);
		HighFanoutRpcs.AddObject(Item);
	}
}

FJsonObject Summary;
Summary.SetNumberField("trackedMulticastRpcs", Metrics.Num());
Summary.SetNumberField("combinedMulticastKBps", CombinedMulticastKBps);
Summary.SetNumberField("maxRecipientsObserved", MaxRecipientsObserved);
Summary.SetArrayField("highFanoutSpikes", HighFanoutRpcs);

UE_LOGFMT(LogAngelscript, Log, "Multicast RPC fanout: {} KB/s aggregate across {} RPCs; {} exceeded {} KB/s.", CombinedMulticastKBps, Metrics.Num(), HighFanoutRpcs.Num(), FanoutSpikeKBps);
CodeMode::SetResultJson(Summary.SaveToString(false));
/** @end */
