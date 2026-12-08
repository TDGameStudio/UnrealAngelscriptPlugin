/**
 * @version v1
 * @summary Audit UNetConnection socket states and LastReceiveTime silence duration against configured timeout thresholds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-net-conn-state-timeout-countdown
 */
/**
 * @begin inspect-net-conn-state-timeout-countdown
 * @summary Measure time since LastReceiveTime on every UNetConnection and flag clients nearing ConnectionTimeout or stuck pending.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for connection timeout audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

float64 DriverElapsed = NetDriver.GetElapsedTime();
float32 ConnTimeout = NetDriver.ConnectionTimeout;
float32 InitTimeout = NetDriver.InitialConnectTimeout;
TArray<UNetConnection> Clients = NetDriver.ClientConnections;

int32 OpenCount = 0;
int32 PendingCount = 0;
int32 ClosedCount = 0;
FJsonArray StallingConnections;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	UNetConnection Conn = Clients[Index];
	if (Conn == nullptr)
	{
		continue;
	}

	EConnectionState State = Conn.GetConnectionState();
	FString StateName = "Unknown";
	if (State == EConnectionState::USOCK_Open)
	{
		OpenCount += 1;
		StateName = "Open";
	}
	else if (State == EConnectionState::USOCK_Pending)
	{
		PendingCount += 1;
		StateName = "Pending";
	}
	else if (State == EConnectionState::USOCK_Closed)
	{
		ClosedCount += 1;
		StateName = "Closed";
	}

	float64 SilentSeconds = DriverElapsed - Conn.LastReceiveTime;
	float32 ActiveLimit = (State == EConnectionState::USOCK_Pending) ? InitTimeout : ConnTimeout;
	float32 RemainingSeconds = ActiveLimit - float32(SilentSeconds);

	if (SilentSeconds > float64(ActiveLimit * 0.5f))
	{
		FJsonObject Item;
		Item.SetStringField("address", Conn.LowLevelDescribe());
		Item.SetStringField("state", StateName);
		Item.SetNumberField("silentSeconds", SilentSeconds);
		Item.SetNumberField("remainingBeforeTimeoutSec", RemainingSeconds);
		StallingConnections.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("openCount", OpenCount);
Report.SetNumberField("pendingCount", PendingCount);
Report.SetNumberField("closedCount", ClosedCount);
Report.SetNumberField("connectionTimeoutSec", ConnTimeout);
Report.SetNumberField("initialConnectTimeoutSec", InitTimeout);
Report.SetArrayField("stallingConnections", StallingConnections);

UE_LOGFMT(LogAngelscript, Log, "Connection state audit: Open={}, Pending={}, Closed={}, Stalling={}.", OpenCount, PendingCount, ClosedCount, StallingConnections.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
