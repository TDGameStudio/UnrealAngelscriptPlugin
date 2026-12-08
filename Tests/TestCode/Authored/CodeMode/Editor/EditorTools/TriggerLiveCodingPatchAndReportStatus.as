/**
 * @version v1
 * @summary Inspects ILiveCodingModule session availability, checks whether a patch build is already running, and optionally triggers an incremental Live Coding compile.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * trigger-live-coding-patch-and-report-status
 */
/**
 * @begin trigger-live-coding-patch-and-report-status
 * @summary Queries ILiveCodingModule readiness, guards against PIE or concurrent compiles, and triggers a non-blocking Live Coding build when requested.
 * @topic CodeMode
 */
bool bTriggerCompile = false;
bool bIsEnabledForSession = LiveCoding::IsEnabledForSession();
bool bHasStarted = LiveCoding::HasStarted();
bool bIsCompiling = LiveCoding::IsCompiling();
bool bIsPlaying = UEditorStatics::IsPlaying();

FString ActionTaken = "InspectOnly";
bool bCompileAccepted = false;

if (!bIsEnabledForSession)
{
	UE_LOGFMT(LogAngelscript, Warning, "Live Coding is disabled for this editor session.");
	ActionTaken = "SkippedDisabled";
}
else if (bIsPlaying)
{
	UE_LOGFMT(LogAngelscript, Warning, "Cannot trigger Live Coding while PIE is active.");
	ActionTaken = "BlockedByPIE";
}
else if (bIsCompiling)
{
	ActionTaken = "AlreadyCompiling";
}
else if (bTriggerCompile)
{
	bCompileAccepted = LiveCoding::Compile();
	ActionTaken = bCompileAccepted ? "CompileTriggered" : "CompileRejected";
}

FJsonObject Report;
Report.SetBoolField("enabledForSession", bIsEnabledForSession);
Report.SetBoolField("hasStarted", bHasStarted);
Report.SetBoolField("wasCompiling", bIsCompiling);
Report.SetBoolField("isInPIE", bIsPlaying);
Report.SetBoolField("compileAccepted", bCompileAccepted);
Report.SetStringField("action", ActionTaken);

UE_LOGFMT(LogAngelscript, Log, "LiveCoding status: enabled={}, started={}, compiling={}, action={}.", bIsEnabledForSession, bHasStarted, bIsCompiling, ActionTaken);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
