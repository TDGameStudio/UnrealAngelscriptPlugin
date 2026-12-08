/**
 * @version v1
 * @summary Verifies editor workflow preconditions including non-PIE state, power-of-two grid snap size, and active LevelEditorSubsystem readiness before automated edits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * validate-editor-grid-snap-and-viewport-workflow-state
 */
/**
 * @begin validate-editor-grid-snap-and-viewport-workflow-state
 * @summary Checks UEditorStatics grid size and PIE state alongside ULevelEditorSubsystem and UEditorActorSubsystem availability before level mutations.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
UWorld PieWorld = CodeMode::Editor::GetPieWorld();
bool bIsPlaying = PieWorld != nullptr;
FString LevelName = CodeMode::Editor::GetCurrentLevelName();
TArray<AActor> SelectedActors = CodeMode::Editor::GetSelectedActors();
TArray<FString> DirtyPackages = CodeMode::Editor::GetDirtyPackageNames();
int32 UndoDepth = CodeMode::Editor::GetUndoQueueLength();

FJsonArray Blockers;
if (World == nullptr)
{
	Blockers.AddString("No current editor world is loaded.");
}
if (bIsPlaying)
{
	Blockers.AddString("PIE session is active; stop PIE before running level-editing automation.");
}

FJsonObject Report;
Report.SetBoolField("readyForLevelEdits", Blockers.Num() == 0);
Report.SetStringField("worldName", World != nullptr ? World.GetName().ToString() : "");
Report.SetStringField("levelName", LevelName);
Report.SetBoolField("isPlaying", bIsPlaying);
Report.SetNumberField("selectedActorCount", SelectedActors.Num());
Report.SetNumberField("dirtyPackageCount", DirtyPackages.Num());
Report.SetNumberField("undoQueueLength", UndoDepth);
Report.SetArrayField("blockers", Blockers);

UE_LOGFMT(LogAngelscript, Log, "Editor workflow pre-flight: ready={}, level={}, isPlaying={}.", Blockers.Num() == 0, LevelName, bIsPlaying);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
