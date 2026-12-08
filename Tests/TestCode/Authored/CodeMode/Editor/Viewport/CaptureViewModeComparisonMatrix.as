/**
 * @version v1
 * @summary Captures a diagnostic screenshot comparison matrix across Lit, LightingOnly, LightComplexity, and ShaderComplexity from the current camera pose.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * capture-view-mode-comparison-matrix
 */
/**
 * @begin capture-view-mode-comparison-matrix
 * @summary Switches the active viewport across four diagnostic view modes, triggers FScreenshotRequest for each mode, and restores the initial view mode.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for view-mode matrix capture.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

EViewModeIndex InitialMode = ActiveViewport.GetViewMode();
TArray<EViewModeIndex> Modes;
Modes.Add(EViewModeIndex::VMI_Lit);
Modes.Add(EViewModeIndex::VMI_LightingOnly);
Modes.Add(EViewModeIndex::VMI_LightComplexity);
Modes.Add(EViewModeIndex::VMI_ShaderComplexity);

TArray<FString> ModeNames;
ModeNames.Add("Lit");
ModeNames.Add("LightingOnly");
ModeNames.Add("LightComplexity");
ModeNames.Add("ShaderComplexity");

FString MatrixDir = FPaths::ProjectSavedDir() + "VisualQA/ViewModeMatrix/" + World.GetName() + "/";
FJsonArray MatrixShots;

for (int32 Index = 0; Index < Modes.Num(); ++Index)
{
	ActiveViewport.SetViewMode(Modes[Index]);
	ActiveViewport.Invalidate();

	FString ShotPath = MatrixDir + ModeNames[Index] + ".png";
	FScreenshotRequest::RequestScreenshot(ShotPath, false, false);

	FJsonObject Item;
	Item.SetStringField("modeName", ModeNames[Index]);
	Item.SetNumberField("viewModeIndex", int32(Modes[Index]));
	Item.SetStringField("filePath", ShotPath);
	MatrixShots.AddObject(Item);
}

ActiveViewport.SetViewMode(InitialMode);
ActiveViewport.Invalidate();

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("capturesQueued", MatrixShots.Num());
Report.SetBoolField("restoredInitialViewMode", ActiveViewport.GetViewMode() == InitialMode);
Report.SetArrayField("matrix", MatrixShots);

UE_LOGFMT(LogAngelscript, Log, "Queued {}-pass view-mode comparison matrix in {}.", MatrixShots.Num(), MatrixDir);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
