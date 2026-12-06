/**
 * @version v1
 * @summary Verifies editor workflow preconditions including non-PIE state, power-of-two grid snap size, and active LevelEditorSubsystem readiness before automated edits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * validate-editor-grid-snap-and-viewport-workflow-state
 */
/**
 * @begin validate-editor-grid-snap-and-viewport-workflow-state
 * @summary Checks UEditorStatics grid size and PIE state alongside ULevelEditorSubsystem and UEditorActorSubsystem availability before level mutations.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
bool bIsPlaying = UEditorStatics::IsPlaying();
float32 GridSize = UEditorStatics::GetGridSize();

ULevelEditorSubsystem LevelSub = ULevelEditorSubsystem::Get();
UEditorActorSubsystem ActorSub = UEditorActorSubsystem::Get();

bool bGridValid = (GridSize == 1.0f || GridSize == 5.0f || GridSize == 10.0f || GridSize == 50.0f || GridSize == 100.0f || GridSize == 2.0f || GridSize == 4.0f || GridSize == 8.0f || GridSize == 16.0f || GridSize == 32.0f || GridSize == 64.0f || GridSize == 128.0f);

FJsonArray Blockers;
if (World == nullptr)
{
	Blockers.AddString("No current editor world is loaded.");
}
if (bIsPlaying)
{
	Blockers.AddString("PIE session is active; stop PIE before running level-editing automation.");
}
if (LevelSub == nullptr)
{
	Blockers.AddString("ULevelEditorSubsystem is unavailable.");
}
if (ActorSub == nullptr)
{
	Blockers.AddString("UEditorActorSubsystem is unavailable.");
}
if (!bGridValid)
{
	Warning(f"Unusual editor grid snap size detected: {GridSize} UU.");
}

FJsonObject Report;
Report.SetBoolField("readyForLevelEdits", Blockers.Num() == 0);
Report.SetStringField("worldName", World != nullptr ? World.GetName() : "");
Report.SetBoolField("isPlaying", bIsPlaying);
Report.SetNumberField("gridSize", GridSize);
Report.SetBoolField("standardGridSize", bGridValid);
Report.SetArrayField("blockers", Blockers);

Log(f"Editor workflow pre-flight: ready={Blockers.Num() == 0}, grid={GridSize}, isPlaying={bIsPlaying}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
