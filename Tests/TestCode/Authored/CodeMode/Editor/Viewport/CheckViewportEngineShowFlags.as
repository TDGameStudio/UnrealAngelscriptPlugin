/**
 * @version v1
 * @summary Audits FEngineShowFlags on the active editor viewport to catch diagnostic overlays accidentally left enabled before art review or capture.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-viewport-engine-show-flags
 */
/**
 * @begin check-viewport-engine-show-flags
 * @summary Inspects key rendering and debug flags in FLevelEditorViewportClient::EngineShowFlags and reports unexpected debug overlays or disabled lighting features.
 * @topic CodeMode
 */
FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available for show-flag audit.");
}

FEngineShowFlags Flags = ActiveViewport.EngineShowFlags;
FJsonArray Warnings;

if (Flags.Collision)
{
	Warnings.AddString("Collision overlay is enabled.");
}
if (Flags.Bounds)
{
	Warnings.AddString("Actor bounds overlay is enabled.");
}
if (Flags.Navigation)
{
	Warnings.AddString("Navigation mesh overlay is enabled.");
}
if (Flags.Grid)
{
	Warnings.AddString("Editor grid is visible.");
}
if (!Flags.PostProcessing)
{
	Warnings.AddString("PostProcessing is disabled.");
}
if (!Flags.Fog)
{
	Warnings.AddString("Fog is disabled.");
}
if (!Flags.AntiAliasing)
{
	Warnings.AddString("AntiAliasing is disabled.");
}

FJsonObject Snapshot;
Snapshot.SetBoolField("fog", Flags.Fog);
Snapshot.SetBoolField("postProcessing", Flags.PostProcessing);
Snapshot.SetBoolField("antiAliasing", Flags.AntiAliasing);
Snapshot.SetBoolField("lumenGlobalIllumination", Flags.LumenGlobalIllumination);
Snapshot.SetBoolField("naniteMeshes", Flags.NaniteMeshes);
Snapshot.SetBoolField("collision", Flags.Collision);
Snapshot.SetBoolField("bounds", Flags.Bounds);
Snapshot.SetBoolField("navigation", Flags.Navigation);
Snapshot.SetBoolField("grid", Flags.Grid);

FJsonObject Report;
Report.SetBoolField("captureReady", Warnings.Num() == 0);
Report.SetNumberField("warningCount", Warnings.Num());
Report.SetArrayField("warnings", Warnings);
Report.SetObjectField("showFlags", Snapshot);

if (Warnings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Viewport show-flag audit raised {} capture-readiness warning(s).", Warnings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Active viewport show flags are clean and capture-ready.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
