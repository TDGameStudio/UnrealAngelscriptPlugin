/**
 * @version v1
 * @summary Queries FLevelEditorModule for the active level viewport tab, active layout identifier, and viewport hosting integrity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * inspect-level-editor-active-viewport-tab-and-layout
 */
/**
 * @begin inspect-level-editor-active-viewport-tab-and-layout
 * @summary Inspects FLevelEditorModule to verify the primary level viewport tab, active tab label, and docked panel count.
 * @topic CodeMode
 */
FLevelEditorLayoutInfo LayoutInfo;
bool bLoaded = LevelEditorInternals::GetActiveLayoutInfo(LayoutInfo);
if (!bLoaded)
{
	Throw("FLevelEditorModule is not loaded or has no active level editor instance.");
}

bool bHasActiveViewport = !LayoutInfo.ActiveViewportTabId.IsEmpty();
if (!bHasActiveViewport)
{
	UE_LOGFMT(LogAngelscript, Warning, "Level Editor currently has no active level viewport tab focused.");
}

FJsonObject Report;
Report.SetStringField("layoutName", LayoutInfo.LayoutName);
Report.SetStringField("activeViewportTabId", LayoutInfo.ActiveViewportTabId);
Report.SetBoolField("hasActiveViewport", bHasActiveViewport);
Report.SetBoolField("isViewportRealtime", LayoutInfo.bViewportRealtime);
Report.SetNumberField("openLevelEditorTabCount", LayoutInfo.OpenTabCount);
Report.SetBoolField("hasWorldOutlinerOpen", LayoutInfo.bWorldOutlinerOpen);
Report.SetBoolField("hasDetailsPanelOpen", LayoutInfo.bDetailsPanelOpen);

UE_LOGFMT(LogAngelscript, Log, "LevelEditor layout '{}': activeViewport='{}', openTabs={}.", LayoutInfo.LayoutName, LayoutInfo.ActiveViewportTabId, LayoutInfo.OpenTabCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
