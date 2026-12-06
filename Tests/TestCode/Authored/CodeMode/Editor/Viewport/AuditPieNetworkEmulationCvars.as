/**
 * @version v1
 * @summary Audits active network emulation console variables during PIE multiplayer sessions to verify latency, jitter, packet loss, and reordering profiles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:RuntimeDeepDebug
 *
 * audit-pie-network-emulation-cvars
 */
/**
 * @begin audit-pie-network-emulation-cvars
 * @summary Reads Net.PktLag, Net.PktLagVariance, Net.PktLoss, Net.PktOrder, and Net.PktDup via FConsoleVariable to report active PIE network conditions.
 * @topic CodeMode
 */
FConsoleVariable PktLagVar("Net.PktLag");
FConsoleVariable PktLagVarianceVar("Net.PktLagVariance");
FConsoleVariable PktLossVar("Net.PktLoss");
FConsoleVariable PktOrderVar("Net.PktOrder");
FConsoleVariable PktDupVar("Net.PktDup");

int32 PktLagMs = PktLagVar.GetInt();
int32 PktLagVarianceMs = PktLagVarianceVar.GetInt();
int32 PktLossPct = PktLossVar.GetInt();
int32 PktOrder = PktOrderVar.GetInt();
int32 PktDupPct = PktDupVar.GetInt();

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
Report.SetBoolField("isPlaying", UEditorStatics::IsPlaying());
Report.SetBoolField("emulationActive", bEmulationActive);
Report.SetStringField("detectedProfile", ProfileTier);
Report.SetNumberField("pktLagMs", PktLagMs);
Report.SetNumberField("pktLagVarianceMs", PktLagVarianceMs);
Report.SetNumberField("pktLossPercent", PktLossPct);
Report.SetNumberField("pktOrderFlag", PktOrder);
Report.SetNumberField("pktDupPercent", PktDupPct);

Log(f"PIE network emulation profile={ProfileTier} (lag={PktLagMs}ms, loss={PktLossPct}%, dup={PktDupPct}%).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
