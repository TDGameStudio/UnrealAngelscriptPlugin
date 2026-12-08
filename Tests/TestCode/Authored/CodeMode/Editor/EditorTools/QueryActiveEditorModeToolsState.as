/**
 * @version v1
 * @summary Queries GLevelEditorModeTools to inspect active editor modes such as Select, Landscape, Foliage, Modeling, Fracture, or MeshPaint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * query-active-editor-mode-tools-state
 */
/**
 * @begin query-active-editor-mode-tools-state
 * @summary Enumerates active mode IDs and tool metadata from FEditorModeTools to verify the current viewport editing context.
 * @topic CodeMode
 */
TArray<FEditorModeStateInfo> ActiveModes;
EditorModeInternals::GetActiveModes(ActiveModes);

FJsonArray ModeList;
bool bIsDefaultSelectOnly = true;

for (int32 Idx = 0; Idx < ActiveModes.Num(); ++Idx)
{
	FEditorModeStateInfo Mode = ActiveModes[Idx];
	bool bIsDefaultMode = (Mode.ModeId == "EM_Default");
	if (!bIsDefaultMode)
	{
		bIsDefaultSelectOnly = false;
	}

	FJsonObject Entry;
	Entry.SetStringField("modeId", Mode.ModeId);
	Entry.SetStringField("displayName", Mode.DisplayName);
	Entry.SetStringField("activeToolName", Mode.ActiveToolName);
	Entry.SetBoolField("usesTransformWidget", Mode.bUsesTransformWidget);
	ModeList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("activeModeCount", ModeList.Num());
Report.SetBoolField("isDefaultSelectOnly", bIsDefaultSelectOnly);
Report.SetArrayField("activeModes", ModeList);

UE_LOGFMT(LogAngelscript, Log, "GLevelEditorModeTools reports {} active editor modes (defaultSelectOnly={}).", ModeList.Num(), bIsDefaultSelectOnly);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
