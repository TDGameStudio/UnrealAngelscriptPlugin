/**
 * @version v1
 * @summary Detects console variables locked by SetByCode or SetByCommandline priority flags that silently block console or scalability tuning.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-console-variable-priority-conflicts
 */
/**
 * @begin check-console-variable-priority-conflicts
 * @summary Inspects IConsoleVariable priority flags on critical rendering and streaming CVars to expose high-priority locks blocking runtime tuning.
 * @topic CodeMode
 */
TArray<FString> WatchedCVars;
WatchedCVars.Add("r.ScreenPercentage");
WatchedCVars.Add("r.Streaming.PoolSize");
WatchedCVars.Add("r.Shadow.Virtual.Enable");
WatchedCVars.Add("r.Lumen.DiffuseIndirect.Allow");
WatchedCVars.Add("r.Nanite.MaxPixelsPerEdge");
WatchedCVars.Add("r.VSync");
WatchedCVars.Add("t.MaxFPS");
WatchedCVars.Add("r.VolumetricFog");

FJsonArray LockedByCodeOrCmdLine;
FJsonArray TunableCVars;

for (int32 Index = 0; Index < WatchedCVars.Num(); ++Index)
{
	FString Name = WatchedCVars[Index];
	FConsoleVariableInfo Info;
	if (!Console::FindCVar(Name, Info))
	{
		UE_LOGFMT(LogAngelscript, Warning, "Watched CVar not registered: {}", Name);
		continue;
	}

	bool bHighPriorityLock = (Info.PriorityName == "SetByCode" || Info.PriorityName == "SetByCommandline" || Info.PriorityName == "SetByDeviceProfile");
	FJsonObject Entry;
	Entry.SetStringField("name", Info.Name);
	Entry.SetStringField("value", Info.StringValue);
	Entry.SetStringField("priority", Info.PriorityName);
	Entry.SetBoolField("blocksConsoleOverride", bHighPriorityLock);

	if (bHighPriorityLock)
	{
		LockedByCodeOrCmdLine.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "CVar {} is locked by {} (value={}).", Info.Name, Info.PriorityName, Info.StringValue);
	}
	else
	{
		TunableCVars.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("watchedCount", WatchedCVars.Num());
Report.SetNumberField("lockedCount", LockedByCodeOrCmdLine.Num());
Report.SetArrayField("lockedCVars", LockedByCodeOrCmdLine);
Report.SetArrayField("tunableCVars", TunableCVars);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} watched CVars; {} have high-priority locks.", WatchedCVars.Num(), LockedByCodeOrCmdLine.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
