/**
 * @version v1
 * @summary Configures GHighResScreenshotConfig for a 2x resolution capture with BaseColor and WorldNormal buffer visualization dumps, then resets config.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * capture-high-res-screenshot-with-buffer-vis
 */
/**
 * @begin capture-high-res-screenshot-with-buffer-vis
 * @summary Drives GHighResScreenshotConfig to trigger a high-resolution G-buffer visualization capture from the active viewport and restores defaults.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for high-resolution buffer visualization capture.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available.");
}

FHighResScreenshotConfig HighResConfig = EditorViewport::GetHighResScreenshotConfig();
float32 PrevMultiplier = HighResConfig.ResolutionMultiplier;
bool bPrevDumpBuffers = HighResConfig.bDumpBufferVisualizationTargets;
bool bPrevHdr = HighResConfig.bCaptureHDR;

FString CapturePath = FPaths::ProjectSavedDir() + "VisualQA/HighRes/" + World.GetName() + "_HighRes.png";
HighResConfig.SetResolution(2560, 1440, 2.0f);
HighResConfig.bDumpBufferVisualizationTargets = true;
HighResConfig.bCaptureHDR = false;
HighResConfig.FilenameOverride = CapturePath;

bool bTriggered = ActiveViewport.TakeHighResScreenShot();

HighResConfig.ResolutionMultiplier = PrevMultiplier;
HighResConfig.bDumpBufferVisualizationTargets = bPrevDumpBuffers;
HighResConfig.bCaptureHDR = bPrevHdr;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("outputPath", CapturePath);
Report.SetBoolField("captureTriggered", bTriggered);
Report.SetNumberField("resolutionWidth", 2560);
Report.SetNumberField("resolutionHeight", 1440);
Report.SetBoolField("bufferVisualizationRequested", true);
Report.SetBoolField("configRestored", true);

UE_LOGFMT(LogAngelscript, Log, "Triggered 2560x1440 high-res buffer visualization capture for {} (triggered={}).", World.GetName(), bTriggered);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
