/**
 * @version v1
 * @summary Audits FEditorModeTools and UInteractiveToolsContext for lingering modal interactive tools or uncommitted tool changes blocking editing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-stuck-interactive-editor-tools-gizmos
 */
/**
 * @begin check-stuck-interactive-editor-tools-gizmos
 * @summary Inspects interactive tool context state, active gizmo count, and pending accept/cancel prompts across active editor modes.
 * @topic CodeMode
 */
FInteractiveToolAuditInfo ToolAudit;
bool bQueried = EditorModeInternals::InspectInteractiveToolsContext(ToolAudit);
if (!bQueried)
{
	Throw("Unable to inspect UInteractiveToolsContext on GLevelEditorModeTools.");
}

bool bHasStuckTool = ToolAudit.bHasActiveTool && (ToolAudit.bCanAccept || ToolAudit.bCanCancel);
if (bHasStuckTool)
{
	UE_LOGFMT(LogAngelscript, Warning, "Interactive tool '{}' is active with pending Accept/Cancel confirmation.", ToolAudit.ActiveToolName);
}

FJsonObject Report;
Report.SetBoolField("hasActiveTool", ToolAudit.bHasActiveTool);
Report.SetStringField("activeToolName", ToolAudit.ActiveToolName);
Report.SetBoolField("canAccept", ToolAudit.bCanAccept);
Report.SetBoolField("canCancel", ToolAudit.bCanCancel);
Report.SetBoolField("hasStuckModalTool", bHasStuckTool);
Report.SetNumberField("activeGizmoCount", ToolAudit.ActiveGizmoCount);
Report.SetStringField("coordSystem", ToolAudit.CoordSystemName);
Report.SetStringField("widgetMode", ToolAudit.WidgetModeName);

UE_LOGFMT(LogAngelscript, Log, "Interactive tools audit: activeTool='{}', stuckModal={}, gizmos={}.", ToolAudit.ActiveToolName, bHasStuckTool, ToolAudit.ActiveGizmoCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
