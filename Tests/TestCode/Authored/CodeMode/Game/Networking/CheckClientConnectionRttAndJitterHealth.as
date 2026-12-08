/**
 * @version v1
 * @summary Audit client UNetConnection round-trip latency, jitter, and packet loss percentages to flag degraded sessions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-client-connection-rtt-and-jitter-health
 */
/**
 * @begin check-client-connection-rtt-and-jitter-health
 * @summary Inspect AvgLag, InLossPercentage, and OutLossPercentage across UNetDriver client connections to surface high-RTT or lossy players.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for connection RTT and loss audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

const float32 HighRttMs = 150.0f;
const float32 HighLossPct = 2.0f;

TArray<UNetConnection> Clients = NetDriver.ClientConnections;
int32 DegradedCount = 0;
float32 WorstRttMs = 0.0f;
FJsonArray DegradedClients;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	float32 AvgRttMs = Conn.AvgLag * 1000.0f;
	float32 InLossPct = Conn.GetInLossPercentage().GetAvgLossPercentage() * 100.0f;
	float32 OutLossPct = Conn.GetOutLossPercentage().GetAvgLossPercentage() * 100.0f;

	if (AvgRttMs > WorstRttMs)
	{
		WorstRttMs = AvgRttMs;
	}

	if (AvgRttMs >= HighRttMs || InLossPct >= HighLossPct || OutLossPct >= HighLossPct)
	{
		DegradedCount += 1;
		FJsonObject Item;
		Item.SetStringField("address", Conn.LowLevelDescribe());
		Item.SetNumberField("avgRttMs", AvgRttMs);
		Item.SetNumberField("inLossPct", InLossPct);
		Item.SetNumberField("outLossPct", OutLossPct);
		Item.SetNumberField("inTotalPackets", Conn.InTotalPackets);
		Item.SetNumberField("outTotalPackets", Conn.OutTotalPackets);
		DegradedClients.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("clientCount", Clients.Num());
Report.SetNumberField("worstRttMs", WorstRttMs);
Report.SetNumberField("degradedClientCount", DegradedCount);
Report.SetArrayField("degradedClients", DegradedClients);

if (DegradedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} degraded client connections (worst RTT {} ms).", DegradedCount, WorstRttMs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} client connections healthy (worst RTT {} ms).", Clients.Num(), WorstRttMs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
