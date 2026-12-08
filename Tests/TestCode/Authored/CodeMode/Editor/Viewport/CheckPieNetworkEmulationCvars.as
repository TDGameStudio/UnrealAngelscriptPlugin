/**
 * @version v1
 * @summary Audits active network emulation console variables during PIE multiplayer sessions to verify latency, jitter, packet loss, and reordering profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * check-pie-network-emulation-cvars
 */
/**
 * @begin check-pie-network-emulation-cvars
 * @summary Reads Net.PktLag, Net.PktLagVariance, Net.PktLoss, Net.PktOrder, and Net.PktDup via FConsoleVariable to report active PIE network conditions.
 * @topic CodeMode
 */
FConsoleVariable PktLagVar("Net.PktLag", 0);
FConsoleVariable PktLagVarianceVar("Net.PktLagVariance", 0);
FConsoleVariable PktLossVar("Net.PktLoss", 0);
FConsoleVariable PktOrderVar("Net.PktOrder", 0);
FConsoleVariable PktDupVar("Net.PktDup", 0);

int32 PktLagMs = PktLagVar.GetInt();
int32 PktLagVarianceMs = PktLagVarianceVar.GetInt();
int32 PktLossPct = PktLossVar.GetInt();
int32 PktOrder = PktOrderVar.GetInt();
int32 PktDupPct = PktDupVar.GetInt();

UWorld World = GetCurrentWorld();
bool bIsPlaying = World != nullptr && World.IsGameWorld();
bool bEmulationActive = (PktLagMs > 0 || PktLagVarianceMs > 0 || PktLossPct > 0 || PktOrder > 0 || PktDupPct > 0);
FString ProfileTier = "CleanLan";
if (PktLossPct >= 5 || PktLagMs >= 150)
{
	ProfileTier = "SevereDegradation";
}
else if (bEmulationActive)
{
	ProfileTier = "ModerateWan";
}

FJsonObject Report;
Report.SetBoolField("isPlaying", bIsPlaying);
Report.SetBoolField("emulationActive", bEmulationActive);
Report.SetStringField("detectedProfile", ProfileTier);
Report.SetNumberField("pktLagMs", PktLagMs);
Report.SetNumberField("pktLagVarianceMs", PktLagVarianceMs);
Report.SetNumberField("pktLossPercent", PktLossPct);
Report.SetNumberField("pktOrderFlag", PktOrder);
Report.SetNumberField("pktDupPercent", PktDupPct);

UE_LOGFMT(LogAngelscript, Log, "PIE network emulation profile={} (lag={}ms, loss={}%, dup={}%).", ProfileTier, PktLagMs, PktLossPct, PktDupPct);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
