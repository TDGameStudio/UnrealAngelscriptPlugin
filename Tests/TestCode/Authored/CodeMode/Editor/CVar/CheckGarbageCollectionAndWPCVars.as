/**
 * @version v1
 * @summary Audits garbage collection and World Partition console variables under gc.* and wp.* for non-default runtime policies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-garbage-collection-and-wpc-vars
 */
/**
 * @begin check-garbage-collection-and-wpc-vars
 * @summary Inspects gc.* and wp.* CVars to flag customized GC clustering, time-slicing, and World Partition streaming grid settings.
 * @topic CodeMode
 */
TArray<FConsoleVariableInfo> GcVars;
Console::ListCVars("gc.", GcVars);
TArray<FConsoleVariableInfo> WpVars;
Console::ListCVars("wp.", WpVars);

FJsonArray GcOverrides;
FJsonArray WpOverrides;
int32 GcReadOnlyCount = 0;
int32 WpReadOnlyCount = 0;

for (int32 Idx = 0; Idx < GcVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = GcVars[Idx];
	if ((Info.Flags & EConsoleVariableFlags::ECVF_ReadOnly) != 0)
	{
		GcReadOnlyCount += 1;
	}
	if (Info.PriorityName != "SetByConstructor" && Info.StringValue != Info.DefaultStringValue)
	{
		FJsonObject Row;
		Row.SetStringField("name", Info.Name);
		Row.SetStringField("value", Info.StringValue);
		Row.SetStringField("defaultValue", Info.DefaultStringValue);
		Row.SetStringField("setBy", Info.PriorityName);
		GcOverrides.AddObject(Row);
	}
}

for (int32 Idx = 0; Idx < WpVars.Num(); ++Idx)
{
	FConsoleVariableInfo Info = WpVars[Idx];
	if ((Info.Flags & EConsoleVariableFlags::ECVF_ReadOnly) != 0)
	{
		WpReadOnlyCount += 1;
	}
	if (Info.PriorityName != "SetByConstructor" && Info.StringValue != Info.DefaultStringValue)
	{
		FJsonObject Row;
		Row.SetStringField("name", Info.Name);
		Row.SetStringField("value", Info.StringValue);
		Row.SetStringField("defaultValue", Info.DefaultStringValue);
		Row.SetStringField("setBy", Info.PriorityName);
		WpOverrides.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("gcTotalCount", GcVars.Num());
Report.SetNumberField("gcReadOnlyCount", GcReadOnlyCount);
Report.SetNumberField("gcOverrideCount", GcOverrides.Num());
Report.SetNumberField("wpTotalCount", WpVars.Num());
Report.SetNumberField("wpReadOnlyCount", WpReadOnlyCount);
Report.SetNumberField("wpOverrideCount", WpOverrides.Num());
Report.SetArrayField("gcOverrides", GcOverrides);
Report.SetArrayField("wpOverrides", WpOverrides);

UE_LOGFMT(LogAngelscript, Log, "Audited {} gc.* ({} overridden) and {} wp.* ({} overridden) CVars.", GcVars.Num(), GcOverrides.Num(), WpVars.Num(), WpOverrides.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
