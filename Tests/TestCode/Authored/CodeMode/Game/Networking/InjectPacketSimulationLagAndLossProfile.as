/**
 * @version v1
 * @summary Inject an FPacketSimulationSettings lag, jitter, packet loss, and reordering profile onto UNetDriver for QA stress testing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inject-packet-simulation-lag-and-loss-profile
 */
/**
 * @begin inject-packet-simulation-lag-and-loss-profile
 * @summary Save current UNetDriver packet simulation settings into CodeMode session state and apply a degraded WAN QA profile.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for packet simulation injection.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Current world has no active UNetDriver.");
}

FPacketSimulationSettings PrevSettings = NetDriver.PacketSimulationSettings;
if (!CodeMode::SessionHas("PrevPktLag"))
{
	CodeMode::SessionSet("PrevPktLag", f"{PrevSettings.PktLag}");
	CodeMode::SessionSet("PrevPktLoss", f"{PrevSettings.PktLoss}");
}

FPacketSimulationSettings DegradedProfile;
DegradedProfile.PktLag = 120;
DegradedProfile.PktLagVariance = 35;
DegradedProfile.PktLoss = 5;
DegradedProfile.PktOrder = 1;
DegradedProfile.PktDup = 2;

NetDriver.SetPacketSimulationSettings(DegradedProfile);

FJsonObject Report;
Report.SetStringField("netDriver", NetDriver.NetDriverName.ToString());
Report.SetNumberField("previousPktLagMs", PrevSettings.PktLag);
Report.SetNumberField("previousPktLossPct", PrevSettings.PktLoss);
Report.SetNumberField("appliedPktLagMs", DegradedProfile.PktLag);
Report.SetNumberField("appliedPktLagVarianceMs", DegradedProfile.PktLagVariance);
Report.SetNumberField("appliedPktLossPct", DegradedProfile.PktLoss);
Report.SetNumberField("appliedPktOrder", DegradedProfile.PktOrder);
Report.SetNumberField("appliedPktDupPct", DegradedProfile.PktDup);

Log(f"Applied WAN QA packet simulation to {NetDriver.NetDriverName}: Lag={DegradedProfile.PktLag}+/-{DegradedProfile.PktLagVariance}ms, Loss={DegradedProfile.PktLoss}%, Dup={DegradedProfile.PktDup}%.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
