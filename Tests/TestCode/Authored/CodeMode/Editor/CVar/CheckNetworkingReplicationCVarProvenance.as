/**
 * @version v1
 * @summary Audits networking console variables under net.* for active packet emulation, Iris replication, or cheat overrides left enabled in Editor.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-networking-replication-c-var-provenance
 */
/**
 * @begin check-networking-replication-c-var-provenance
 * @summary Scans net.* console variables to detect active packet loss simulation, latency injection, and replication priority overrides.
 * @topic CodeMode
 */
TArray<FConsoleVariableInfo> NetVars;
Console::ListCVars("net.", NetVars);

FJsonArray ActivePktSimVars;
FJsonArray OtherNetOverrides;

for (int32 Idx = 0; Idx < NetVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = NetVars[Idx];
	if (Info.PriorityName == "SetByConstructor" || Info.StringValue == Info.DefaultStringValue)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("name", Info.Name);
	Entry.SetStringField("value", Info.StringValue);
	Entry.SetStringField("defaultValue", Info.DefaultStringValue);
	Entry.SetStringField("setBy", Info.PriorityName);
	Entry.SetBoolField("isCheat", (Info.Flags & EConsoleVariableFlags::ECVF_Cheat) != 0);

	if (Info.Name.Contains("PktLoss") || Info.Name.Contains("PktLag") || Info.Name.Contains("PktDup") || Info.Name.Contains("PktOrder"))
	{
		ActivePktSimVars.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Network packet emulation CVar is active: {}={} ({}).", Info.Name, Info.StringValue, Info.PriorityName);
	}
	else if (OtherNetOverrides.Num() < 50)
	{
		OtherNetOverrides.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalNetCVars", NetVars.Num());
Report.SetNumberField("activePacketSimCount", ActivePktSimVars.Num());
Report.SetNumberField("otherOverrideCount", OtherNetOverrides.Num());
Report.SetArrayField("packetSimulationVars", ActivePktSimVars);
Report.SetArrayField("otherOverrides", OtherNetOverrides);

UE_LOGFMT(LogAngelscript, Log, "Audited {} net.* CVars: {} packet-simulation overrides, {} other overrides.", NetVars.Num(), ActivePktSimVars.Num(), OtherNetOverrides.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
