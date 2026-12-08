/**
 * @version v1
 * @summary Audits active AngelscriptToolset logpoints across loaded modules to flag stale or orphaned probes targeting unloaded files.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * check-active-logpoints-and-breakpoints
 */
/**
 * @begin check-active-logpoints-and-breakpoints
 * @summary Lists all active AngelscriptToolset logpoints and verifies each target script file still exists and belongs to a loaded module.
 * @topic CodeMode
 */
TArray<FAngelscriptLogpointInfo> ActiveLogpoints;
AngelscriptToolset::GetActiveLogpoints(ActiveLogpoints);

int32 StaleCount = 0;
int32 HighHitCount = 0;
FJsonArray StaleProbes;

for (int32 Index = 0; Index < ActiveLogpoints.Num(); ++Index)
{
	FAngelscriptLogpointInfo Info = ActiveLogpoints[Index];
	bool bFileExists = FPaths::FileExists(Info.ScriptFilePath);
	bool bModuleLoaded = AngelscriptToolset::IsScriptModuleLoaded(Info.ModuleName);

	if (Info.HitCount > 1000)
	{
		HighHitCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "High-frequency logpoint id={} on {}:{} has {} hits.", Info.LogpointId, Info.ScriptFilePath, Info.LineNumber, Info.HitCount);
	}

	if (!bFileExists || !bModuleLoaded)
	{
		StaleCount += 1;
		FJsonObject Entry;
		Entry.SetNumberField("logpointId", Info.LogpointId);
		Entry.SetStringField("filePath", Info.ScriptFilePath);
		Entry.SetNumberField("line", Info.LineNumber);
		Entry.SetBoolField("fileExists", bFileExists);
		Entry.SetBoolField("moduleLoaded", bModuleLoaded);
		StaleProbes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("activeLogpointCount", ActiveLogpoints.Num());
Report.SetNumberField("staleLogpointCount", StaleCount);
Report.SetNumberField("highHitLogpointCount", HighHitCount);
Report.SetArrayField("staleProbes", StaleProbes);

UE_LOGFMT(LogAngelscript, Log, "Audited {} active logpoints; flagged {} stale and {} high-frequency probes.", ActiveLogpoints.Num(), StaleCount, HighHitCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
