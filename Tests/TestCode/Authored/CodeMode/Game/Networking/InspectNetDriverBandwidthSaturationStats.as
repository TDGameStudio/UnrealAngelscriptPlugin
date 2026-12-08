/**
 * @version v1
 * @summary Inspect UNetDriver ingress and egress bandwidth rates and per-connection saturation against MaxInternetClientRate.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-net-driver-bandwidth-saturation-stats
 */
/**
 * @begin inspect-net-driver-bandwidth-saturation-stats
 * @summary Read UNetDriver packet and byte throughput counters and flag client connections exceeding 80 percent of configured client rate.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for UNetDriver bandwidth inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

int32 MaxClientRate = NetDriver.MaxInternetClientRate;
float32 SaturationThreshold = 0.80f;
int32 SaturatedCount = 0;
FJsonArray ConnectionStats;

TArray<UNetConnection> Clients = NetDriver.ClientConnections;
for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	float32 OutBytesPerSec = float32(Conn.OutBytesPerSecond);
	float32 InBytesPerSec = float32(Conn.InBytesPerSecond);
	float32 SaturationRatio = MaxClientRate > 0 ? (OutBytesPerSec / float32(MaxClientRate)) : 0.0f;
	bool bSaturated = SaturationRatio >= SaturationThreshold;
	if (bSaturated)
	{
		SaturatedCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("address", Conn.LowLevelDescribe());
	Entry.SetNumberField("inBytesPerSec", InBytesPerSec);
	Entry.SetNumberField("outBytesPerSec", OutBytesPerSec);
	Entry.SetNumberField("inPacketsPerSec", Conn.InPacketsPerSecond);
	Entry.SetNumberField("outPacketsPerSec", Conn.OutPacketsPerSecond);
	Entry.SetNumberField("saturationRatio", SaturationRatio);
	Entry.SetBoolField("isSaturated", bSaturated);
	ConnectionStats.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("netDriverName", NetDriver.NetDriverName.ToString());
Report.SetNumberField("driverInBytesPerSec", NetDriver.InBytesPerSecond);
Report.SetNumberField("driverOutBytesPerSec", NetDriver.OutBytesPerSecond);
Report.SetNumberField("driverInPacketsPerSec", NetDriver.InPacketsPerSecond);
Report.SetNumberField("driverOutPacketsPerSec", NetDriver.OutPacketsPerSecond);
Report.SetNumberField("maxInternetClientRate", MaxClientRate);
Report.SetNumberField("clientCount", Clients.Num());
Report.SetNumberField("saturatedClients", SaturatedCount);
Report.SetArrayField("connections", ConnectionStats);

UE_LOGFMT(LogAngelscript, Log, "UNetDriver {}: Out={} B/s, In={} B/s, {}/{} clients saturated.", NetDriver.NetDriverName, NetDriver.OutBytesPerSecond, NetDriver.InBytesPerSecond, SaturatedCount, Clients.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
