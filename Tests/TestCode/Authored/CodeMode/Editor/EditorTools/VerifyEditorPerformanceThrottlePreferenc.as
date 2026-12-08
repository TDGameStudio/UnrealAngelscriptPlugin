/**
 * @version v1
 * @summary Audits UEditorPerformanceSettings CPU throttling, DDC notifications, and viewport scaling settings against studio workstation standards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * verify-editor-performance-and-throttle-preferences
 */
/**
 * @begin verify-editor-performance-and-throttle-preferences
 * @summary Inspects UEditorPerformanceSettings CDO properties to flag background CPU throttling or disabled DDC health notifications.
 * @topic CodeMode
 */
UObject PerfSettings = Reflection::FindDefaultObjectByClassPath("/Script/UnrealEd.EditorPerformanceSettings");
if (PerfSettings == nullptr)
{
	Throw("UEditorPerformanceSettings CDO could not be resolved.");
}

FString ThrottleCpuStr;
FString MonitorEditorPerfStr;
FString EnableSharedDdcNotifStr;
FString OverrideDpiScalingStr;

CodeMode::Reflection::GetPropertyText(PerfSettings, "bThrottleCPUWhenNotForeground", ThrottleCpuStr);
CodeMode::Reflection::GetPropertyText(PerfSettings, "bMonitorEditorPerformance", MonitorEditorPerfStr);
CodeMode::Reflection::GetPropertyText(PerfSettings, "bEnableSharedDDCPerformanceNotifications", EnableSharedDdcNotifStr);
CodeMode::Reflection::GetPropertyText(PerfSettings, "bOverrideDPIBasedEditorViewportScaling", OverrideDpiScalingStr);

bool bThrottleBackgroundCpu = ThrottleCpuStr == "True";
bool bSharedDdcNotif = EnableSharedDdcNotifStr == "True";
bool bMonitorPerf = MonitorEditorPerfStr == "True";

FJsonArray Deviations;
if (bThrottleBackgroundCpu)
{
	FJsonObject Dev;
	Dev.SetStringField("property", "bThrottleCPUWhenNotForeground");
	Dev.SetStringField("actual", ThrottleCpuStr);
	Dev.SetStringField("recommended", "False");
	Dev.SetStringField("reason", "Throttling background CPU slows down PIE multiplayer clients and automated tests.");
	Deviations.AddObject(Dev);
}
if (!bSharedDdcNotif)
{
	FJsonObject Dev;
	Dev.SetStringField("property", "bEnableSharedDDCPerformanceNotifications");
	Dev.SetStringField("actual", EnableSharedDdcNotifStr);
	Dev.SetStringField("recommended", "True");
	Dev.SetStringField("reason", "Artists should be alerted when Shared DDC connectivity degrades.");
	Deviations.AddObject(Dev);
}

bool bCompliant = Deviations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("performancePrefsCompliant", bCompliant);
Report.SetBoolField("throttleCpuWhenNotForeground", bThrottleBackgroundCpu);
Report.SetBoolField("monitorEditorPerformance", bMonitorPerf);
Report.SetBoolField("sharedDdcNotificationsEnabled", bSharedDdcNotif);
Report.SetStringField("overrideDpiViewportScaling", OverrideDpiScalingStr);
Report.SetNumberField("deviationCount", Deviations.Num());
Report.SetArrayField("deviations", Deviations);

if (!bCompliant)
{
	UE_LOGFMT(LogAngelscript, Warning, "Editor performance preferences deviated on {} studio workstation guidelines.", Deviations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Editor performance and throttling preferences match studio workstation standards.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
