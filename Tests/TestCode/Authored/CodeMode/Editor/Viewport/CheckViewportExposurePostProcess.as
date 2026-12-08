/**
 * @version v1
 * @summary Audits active editor viewport exposure override settings against level post-process volumes to catch lighting authored under locked EV100.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-viewport-exposure-post-process
 */
/**
 * @begin check-viewport-exposure-post-process
 * @summary Inspects FLevelEditorViewportClient::ExposureSettings and compares fixed EV100 state against unbounded level APostProcessVolume actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for exposure audit.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

bool bViewportFixedExposure = ActiveViewport.ExposureSettings.bFixed;
float32 ViewportFixedEv100 = ActiveViewport.ExposureSettings.FixedEV100;

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 UnboundVolumeCount = 0;
for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Volume = Volumes[Index];
	if (Volume != nullptr && Volume.bUnbound && Volume.bEnabled)
	{
		UnboundVolumeCount += 1;
	}
}

bool bExposureMismatchRisk = bViewportFixedExposure && UnboundVolumeCount > 0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("viewportFixedExposure", bViewportFixedExposure);
Report.SetNumberField("viewportFixedEv100", ViewportFixedEv100);
Report.SetNumberField("postProcessVolumeCount", Volumes.Num());
Report.SetNumberField("enabledUnboundVolumes", UnboundVolumeCount);
Report.SetBoolField("exposureMismatchRisk", bExposureMismatchRisk);

if (bExposureMismatchRisk)
{
	UE_LOGFMT(LogAngelscript, Warning, "Viewport has fixed EV100 ({}) overriding {} unbound post-process volume(s).", ViewportFixedEv100, UnboundVolumeCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Viewport exposure audit clean (fixed={}, unboundVolumes={}).", bViewportFixedExposure, UnboundVolumeCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
