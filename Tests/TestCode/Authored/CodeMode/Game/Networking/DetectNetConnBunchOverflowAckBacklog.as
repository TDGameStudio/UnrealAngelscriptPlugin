/**
 * @version v1
 * @summary Detect UNetConnection reliable bunch backlog and unacknowledged packet windows approaching overflow disconnect.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-net-conn-bunch-overflow-ack-backlog
 */
/**
 * @begin detect-net-conn-bunch-overflow-ack-backlog
 * @summary Inspect OutPacketId minus OutAckPacketId and QueuedBits across active UNetConnections to warn before reliable buffer overflow.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for bunch overflow diagnostics.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const int32 HighUnackedWindow = 128;
const int32 HighQueuedBits = 65536;
TArray<UNetConnection> Clients = NetDriver.ClientConnections;
FJsonArray AtRiskConnections;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	int32 UnackedPackets = Conn.OutPacketId - Conn.OutAckPacketId;
	int32 QueuedBits = Conn.QueuedBits;
	int32 SendBufferBits = Conn.SendBuffer.GetNumBits();

	if (UnackedPackets >= HighUnackedWindow || QueuedBits >= HighQueuedBits)
	{
		FJsonObject Item;
		Item.SetStringField("address", Conn.LowLevelDescribe());
		Item.SetNumberField("unackedPacketWindow", UnackedPackets);
		Item.SetNumberField("queuedBits", QueuedBits);
		Item.SetNumberField("sendBufferBits", SendBufferBits);
		Item.SetNumberField("openChannels", Conn.OpenChannels.Num());
		AtRiskConnections.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedClients", Clients.Num());
Report.SetNumberField("atRiskCount", AtRiskConnections.Num());
Report.SetArrayField("atRiskConnections", AtRiskConnections);

UE_LOGFMT(LogAngelscript, Log, "Ack backlog audit checked {} connections; {} approaching reliable buffer saturation.", Clients.Num(), AtRiskConnections.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
