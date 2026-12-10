/**
 * @summary Inspect Iris UReplicationSystem activation status, max connection capacity, bridge class, and replicated object totals.
 * @topic CodeMode, GameTest, Game, Networking, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin inspect-iris-replication-system-overview
 * @summary Query UNetDriver GetReplicationSystem and UObjectReplicationBridge to summarize live Iris replication state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris UReplicationSystem inspection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
if (RepSystem == nullptr)
{
	FJsonObject DisabledReport;
	DisabledReport.SetBoolField("irisEnabled", false);
	DisabledReport.SetStringField("netDriver", NetDriver.NetDriverName.ToString());
	UE_LOGFMT(LogAngelscript, Warning, "Iris UReplicationSystem is not active on the current UNetDriver.");
	CodeMode::SetResultJson(DisabledReport.SaveToString(false));
}
else
{
	FIrisSystemOverview Overview = IrisDebug::GetReplicationSystemOverview(RepSystem);

	FJsonObject Report;
	Report.SetBoolField("irisEnabled", true);
	Report.SetStringField("netDriver", NetDriver.NetDriverName.ToString());
	Report.SetBoolField("isServer", RepSystem.IsServer());
	Report.SetNumberField("maxConnectionCount", RepSystem.GetMaxConnectionCount());
	Report.SetNumberField("activeConnectionCount", Overview.ActiveConnectionCount);
	Report.SetNumberField("registeredNetObjects", Overview.RegisteredNetObjectCount);
	Report.SetNumberField("activeSubobjects", Overview.ActiveSubobjectCount);
	Report.SetStringField("replicationBridgeClass", Overview.BridgeClassName);

	UE_LOGFMT(LogAngelscript, Log, "Iris active on {}: Server={}, Connections={}/{}, NetObjects={}.", NetDriver.NetDriverName, RepSystem.IsServer(), Overview.ActiveConnectionCount, RepSystem.GetMaxConnectionCount(), Overview.RegisteredNetObjectCount);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
