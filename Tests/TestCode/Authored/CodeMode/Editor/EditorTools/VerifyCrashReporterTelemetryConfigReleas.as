/**
 * @version v1
 * @summary Verifies CrashReportClient endpoint, unattended crash submission, and debug symbol packaging settings for shipping telemetry compliance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * verify-crash-reporter-and-telemetry-config-for-release
 */
/**
 * @begin verify-crash-reporter-and-telemetry-config-for-release
 * @summary Audits CrashReportClient and PackagingSettings INI sections via GConfig to ensure crash telemetry and symbols are configured for release.
 * @topic CodeMode
 */
FString CrashSection = "CrashReportClient";
FString PackagingSection = "/Script/UnrealEd.ProjectPackagingSettings";

FString DataRouterUrl;
Config::GetString(CrashSection, "DataRouterUrl", DataRouterUrl, "DefaultEngine.ini");

bool bSendUnattended = false;
Config::GetBool(CrashSection, "bSendUnattendedBugReports", bSendUnattended, "DefaultEngine.ini");

bool bIncludeCrashReporter = false;
Config::GetBool(PackagingSection, "IncludeCrashReporter", bIncludeCrashReporter, "DefaultGame.ini");

bool bIncludeDebugFiles = false;
Config::GetBool(PackagingSection, "IncludeDebugFiles", bIncludeDebugFiles, "DefaultGame.ini");

FJsonArray Issues;
if (!bIncludeCrashReporter)
{
	Issues.AddString("IncludeCrashReporter is false in DefaultGame.ini; shipping crashes will not be captured.");
}
if (DataRouterUrl.IsEmpty() || !DataRouterUrl.StartsWith("https://"))
{
	Issues.AddString(FString::Format("CrashReportClient DataRouterUrl '{}' is empty or non-HTTPS.", DataRouterUrl));
}
if (bIncludeDebugFiles)
{
	Issues.AddString("IncludeDebugFiles=True ships PDB symbols to end users; archive symbols externally instead.");
}

FJsonObject Report;
Report.SetBoolField("passed", Issues.Num() == 0);
Report.SetStringField("dataRouterUrl", DataRouterUrl);
Report.SetBoolField("sendUnattendedBugReports", bSendUnattended);
Report.SetBoolField("includeCrashReporter", bIncludeCrashReporter);
Report.SetBoolField("includeDebugFiles", bIncludeDebugFiles);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Verified release crash reporter and telemetry config: {} issues.", Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
