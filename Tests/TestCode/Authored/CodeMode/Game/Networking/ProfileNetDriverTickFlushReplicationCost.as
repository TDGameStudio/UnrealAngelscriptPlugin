/**
 * @version v1
 * @summary Profile UNetDriver server tick flush rate and replication consider-list volume against NetServerMaxTickRate.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-net-driver-tick-flush-replication-cost
 */
/**
 * @begin profile-net-driver-tick-flush-replication-cost
 * @summary Capture UNetDriver server tick budget, elapsed net time, and NetworkObjectList size to diagnose server replication stalls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for UNetDriver tick flush profiling.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

float32 MaxTickRate = NetDriver.NetServerMaxTickRate;
float32 TargetTickMs = MaxTickRate > 0.0f ? (1000.0f / MaxTickRate) : 33.33f;
float32 WorldDeltaMs = World.GetDeltaSeconds() * 1000.0f;
float32 ElapsedNetTime = NetDriver.GetElapsedTime();
int32 ActiveNetObjects = NetDriver.GetNetworkObjectList().GetActiveObjects().Num();
int32 AllNetObjects = NetDriver.GetNetworkObjectList().GetAllObjects().Num();
int32 DormantNetObjects = AllNetObjects - ActiveNetObjects;

bool bOverBudget = WorldDeltaMs > TargetTickMs;

FJsonObject Report;
Report.SetStringField("netDriver", NetDriver.NetDriverName.ToString());
Report.SetNumberField("netServerMaxTickRate", MaxTickRate);
Report.SetNumberField("targetTickBudgetMs", TargetTickMs);
Report.SetNumberField("worldDeltaMs", WorldDeltaMs);
Report.SetBoolField("exceedingTickBudget", bOverBudget);
Report.SetNumberField("elapsedNetTimeSec", ElapsedNetTime);
Report.SetNumberField("allNetworkObjects", AllNetObjects);
Report.SetNumberField("activeNetworkObjects", ActiveNetObjects);
Report.SetNumberField("dormantNetworkObjects", DormantNetObjects);
Report.SetNumberField("clientConnections", NetDriver.ClientConnections.Num());

UE_LOGFMT(LogAngelscript, Log, "NetDriver tick profile: {}/{} active net objects, frame={} ms vs target={} ms.", ActiveNetObjects, AllNetObjects, WorldDeltaMs, TargetTickMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
