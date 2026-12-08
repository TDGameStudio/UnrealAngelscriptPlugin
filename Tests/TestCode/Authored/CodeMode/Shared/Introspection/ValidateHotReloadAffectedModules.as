/**
 * @version v1
 * @summary Inspects the latest incremental HotReload report from UAngelscriptCompileToolset to measure dirty files, transitive recompiles, and reload latency.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * validate-hot-reload-affected-modules
 */
/**
 * @begin validate-hot-reload-affected-modules
 * @summary Reads UAngelscriptCompileToolset::GetLastHotReloadReport to verify incremental hot-reload blast radius and class layout patch counts.
 * @topic CodeMode
 */
FAngelscriptHotReloadReport ReloadReport;
bool bHasReport = UAngelscriptCompileToolset::GetLastHotReloadReport(ReloadReport);

FJsonArray DirtyFiles;
for (int32 Index = 0; Index < ReloadReport.DirtySourceFiles.Num() && DirtyFiles.Num() < 40; ++Index)
{
	DirtyFiles.AddString(ReloadReport.DirtySourceFiles[Index]);
}

FJsonArray RecompiledModules;
for (int32 Index = 0; Index < ReloadReport.RecompiledModules.Num() && RecompiledModules.Num() < 60; ++Index)
{
	RecompiledModules.AddString(ReloadReport.RecompiledModules[Index]);
}

float32 AmplificationRatio = ReloadReport.DirtySourceFiles.Num() > 0
	? float32(ReloadReport.RecompiledModules.Num()) / float32(ReloadReport.DirtySourceFiles.Num())
	: 0.0f;

if (bHasReport && AmplificationRatio > 8.0f)
{
	UE_LOGFMT(LogAngelscript, Warning, "High hot-reload blast radius: {} dirty files triggered {} module recompiles.", ReloadReport.DirtySourceFiles.Num(), ReloadReport.RecompiledModules.Num());
}

FJsonObject Report;
Report.SetBoolField("hasReport", bHasReport);
Report.SetNumberField("reloadGeneration", ReloadReport.ReloadGeneration);
Report.SetBoolField("succeeded", ReloadReport.bSucceeded);
Report.SetNumberField("dirtyFileCount", ReloadReport.DirtySourceFiles.Num());
Report.SetNumberField("recompiledModuleCount", ReloadReport.RecompiledModules.Num());
Report.SetNumberField("patchedClassCount", ReloadReport.PatchedClassCount);
Report.SetNumberField("reloadDurationMs", ReloadReport.DurationMs);
Report.SetNumberField("amplificationRatio", AmplificationRatio);
Report.SetArrayField("dirtyFiles", DirtyFiles);
Report.SetArrayField("recompiledModules", RecompiledModules);

UE_LOGFMT(LogAngelscript, Log, "Last HotReload gen={}: {} modules recompiled in {} ms (success={}).", ReloadReport.ReloadGeneration, ReloadReport.RecompiledModules.Num(), ReloadReport.DurationMs, ReloadReport.bSucceeded);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
