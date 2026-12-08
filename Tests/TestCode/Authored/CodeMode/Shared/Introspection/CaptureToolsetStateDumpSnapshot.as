/**
 * @version v1
 * @summary Captures an engine-level AngelScript StateDump snapshot via UAngelscriptInspectionToolset for world-agnostic health diagnostics.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * capture-toolset-state-dump-snapshot
 */
/**
 * @begin capture-toolset-state-dump-snapshot
 * @summary Invokes UAngelscriptInspectionToolset::CaptureStateDump to summarize loaded modules, script classes, VM contexts, and bytecode memory.
 * @topic CodeMode
 */
FAngelscriptStateDumpSnapshot Snapshot;
bool bCaptured = UAngelscriptInspectionToolset::CaptureStateDump(Snapshot);

FJsonArray TopModules;
for (int32 Index = 0; Index < Snapshot.LargestModules.Num() && TopModules.Num() < 20; ++Index)
{
	FJsonObject ModObj;
	ModObj.SetStringField("moduleName", Snapshot.LargestModules[Index].ModuleName);
	ModObj.SetNumberField("bytecodeBytes", Snapshot.LargestModules[Index].BytecodeBytes);
	ModObj.SetNumberField("functionCount", Snapshot.LargestModules[Index].FunctionCount);
	TopModules.AddObject(ModObj);
}

FJsonObject Report;
Report.SetBoolField("captured", bCaptured);
Report.SetNumberField("loadedModuleCount", Snapshot.LoadedModuleCount);
Report.SetNumberField("scriptClassCount", Snapshot.ScriptClassCount);
Report.SetNumberField("scriptStructCount", Snapshot.ScriptStructCount);
Report.SetNumberField("activeVmContexts", Snapshot.ActiveVmContextCount);
Report.SetNumberField("pooledVmContexts", Snapshot.PooledVmContextCount);
Report.SetNumberField("totalBytecodeBytes", Snapshot.TotalBytecodeBytes);
Report.SetBoolField("hasPendingHotReload", Snapshot.bHasPendingHotReload);
Report.SetArrayField("largestModules", TopModules);

UE_LOGFMT(LogAngelscript, Log, "Captured StateDump snapshot: {} modules, {} script classes, {} bytecode bytes.", Snapshot.LoadedModuleCount, Snapshot.ScriptClassCount, Snapshot.TotalBytecodeBytes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
