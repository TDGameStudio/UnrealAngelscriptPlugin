/**
 * @version v1
 * @summary Switches the active editor viewport into clean Game View with editor gizmos and selection outlines hidden for unobstructed visual review.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * configure-viewport-game-view-and-hide-gizmos
 */
/**
 * @begin configure-viewport-game-view-and-hide-gizmos
 * @summary Enables Game View and hides transform widgets and selection outlines on FLevelEditorViewportClient while storing prior state in session memory.
 * @topic CodeMode
 */
FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available.");
}

bool bPriorGameView = ActiveViewport.IsInGameView();
bool bPriorSelectionOutline = ActiveViewport.EngineShowFlags.SelectionOutline;
bool bPriorModeWidgets = ActiveViewport.EngineShowFlags.ModeWidgets;

CodeMode::SessionSet("PriorViewportGameView", bPriorGameView ? "true" : "false");

ActiveViewport.SetGameView(true);
ActiveViewport.EngineShowFlags.SetSelectionOutline(false);
ActiveViewport.EngineShowFlags.SetModeWidgets(false);
ActiveViewport.SetShowStats(false);
ActiveViewport.Invalidate();

FJsonObject Report;
Report.SetBoolField("priorGameView", bPriorGameView);
Report.SetBoolField("priorSelectionOutline", bPriorSelectionOutline);
Report.SetBoolField("priorModeWidgets", bPriorModeWidgets);
Report.SetBoolField("currentGameView", ActiveViewport.IsInGameView());
Report.SetBoolField("currentSelectionOutline", ActiveViewport.EngineShowFlags.SelectionOutline);
Report.SetBoolField("currentModeWidgets", ActiveViewport.EngineShowFlags.ModeWidgets);

UE_LOGFMT(LogAngelscript, Log, "Configured active editor viewport into clean Game View with gizmos and selection outlines hidden.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
