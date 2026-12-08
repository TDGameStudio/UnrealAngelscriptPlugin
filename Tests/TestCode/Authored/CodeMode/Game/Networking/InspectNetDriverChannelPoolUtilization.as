/**
 * @version v1
 * @summary Inspect UNetConnection channel table utilization against MaxChannels to prevent channel-index exhaustion.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-net-driver-channel-pool-utilization
 */
/**
 * @begin inspect-net-driver-channel-pool-utilization
 * @summary Check OpenChannels count against MaxChannels on every UNetConnection and flag clients exceeding 70 percent channel occupancy.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for channel pool utilization inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

TArray<UNetConnection> Clients = NetDriver.ClientConnections;
int32 HighUtilizationClients = 0;
int32 PeakOpenChannels = 0;
FJsonArray UtilizationRows;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	int32 OpenCount = Conn.OpenChannels.Num();
	int32 MaxChannels = Conn.Channels.Num();
	float32 Utilization = MaxChannels > 0 ? (float32(OpenCount) / float32(MaxChannels)) : 0.0f;

	if (OpenCount > PeakOpenChannels)
	{
		PeakOpenChannels = OpenCount;
	}

	bool bNearLimit = Utilization >= 0.70f;
	if (bNearLimit)
	{
		HighUtilizationClients += 1;
	}

	FJsonObject Row;
	Row.SetStringField("address", Conn.LowLevelDescribe());
	Row.SetNumberField("openChannels", OpenCount);
	Row.SetNumberField("maxChannels", MaxChannels);
	Row.SetNumberField("utilizationRatio", Utilization);
	Row.SetBoolField("nearLimit", bNearLimit);
	UtilizationRows.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("clientCount", Clients.Num());
Report.SetNumberField("peakOpenChannels", PeakOpenChannels);
Report.SetNumberField("highUtilizationClients", HighUtilizationClients);
Report.SetArrayField("connections", UtilizationRows);

UE_LOGFMT(LogAngelscript, Log, "Channel pool audit: peak {} open channels across {} clients ({} >= 70% full).", PeakOpenChannels, Clients.Num(), HighUtilizationClients);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
