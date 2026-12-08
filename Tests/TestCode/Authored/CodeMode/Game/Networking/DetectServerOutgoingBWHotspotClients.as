/**
 * @version v1
 * @summary Identify server outgoing bandwidth hotspot clients receiving a disproportionate share of egress replication traffic.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-server-outgoing-bw-hotspot-clients
 */
/**
 * @begin detect-server-outgoing-bw-hotspot-clients
 * @summary Calculate each UNetConnection share of total server egress bytes per second and flag outlier clients consuming over double the mean.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for egress bandwidth hotspot detection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TArray<UNetConnection> Clients = NetDriver.ClientConnections;
float64 TotalOutBytesPerSec = 0.0;
for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	if (Clients[Index] != nullptr)
	{
		TotalOutBytesPerSec += float64(Clients[Index].OutBytesPerSecond);
	}
}

float64 MeanOutBytesPerSec = Clients.Num() > 0 ? (TotalOutBytesPerSec / float64(Clients.Num())) : 0.0;
FJsonArray HotspotClients;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	float64 ClientOut = float64(Conn.OutBytesPerSecond);
	float64 SharePct = TotalOutBytesPerSec > 0.0 ? (ClientOut / TotalOutBytesPerSec) * 100.0 : 0.0;
	if (MeanOutBytesPerSec > 0.0 && ClientOut >= MeanOutBytesPerSec * 2.0)
	{
		FJsonObject Item;
		Item.SetStringField("address", Conn.LowLevelDescribe());
		Item.SetNumberField("outBytesPerSec", ClientOut);
		Item.SetNumberField("outBunchesPerSec", Conn.OutBunchesPerSecond);
		Item.SetNumberField("egressSharePct", SharePct);
		Item.SetNumberField("openChannels", Conn.OpenChannels.Num());
		HotspotClients.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("clientCount", Clients.Num());
Report.SetNumberField("totalServerOutBytesPerSec", TotalOutBytesPerSec);
Report.SetNumberField("meanClientOutBytesPerSec", MeanOutBytesPerSec);
Report.SetNumberField("hotspotCount", HotspotClients.Num());
Report.SetArrayField("hotspots", HotspotClients);

UE_LOGFMT(LogAngelscript, Log, "Server egress hotspot audit: total={} B/s, mean={} B/s, {} hotspot clients.", TotalOutBytesPerSec, MeanOutBytesPerSec, HotspotClients.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
