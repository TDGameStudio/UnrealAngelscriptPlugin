/**
 * @version v1
 * @summary Audits ULensComponent attachments on ACineCameraActor instances for missing ULensFile references and filmback sensor parity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-lens-comp-cine-camera-binding-parity
 */
/**
 * @begin check-lens-comp-cine-camera-binding-parity
 * @summary Compares ACineCameraActor filmback dimensions against the assigned ULensComponent ULensFile sensor dimensions and checks distortion evaluation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 SensorToleranceMm = 0.25f;

TArray<ACineCameraActor> CineCameras;
GetAllActorsOfClass(CineCameras);

FJsonArray BindingMismatches;
int32 InspectedLensCameras = 0;

for (int32 Index = 0; Index < CineCameras.Num(); ++Index)
{
	ACineCameraActor Cam = CineCameras[Index];
	if (Cam == nullptr || !VpAudit::HasLensComponent(Cam))
	{
		continue;
	}

	InspectedLensCameras += 1;
	bool bHasLensFile = VpAudit::HasLensComponentAssignedFile(Cam);
	bool bApplyDistortion = VpAudit::IsLensComponentApplyingDistortion(Cam);
	float32 CamSensorW = Cam.CineCameraComponent.Filmback.SensorWidth;
	float32 CamSensorH = Cam.CineCameraComponent.Filmback.SensorHeight;
	float32 LensSensorW = VpAudit::GetLensComponentSensorWidthMm(Cam);
	float32 LensSensorH = VpAudit::GetLensComponentSensorHeightMm(Cam);

	bool bSensorMismatch = bHasLensFile && (FMath::Abs(CamSensorW - LensSensorW) > SensorToleranceMm || FMath::Abs(CamSensorH - LensSensorH) > SensorToleranceMm);
	if (!bHasLensFile || !bApplyDistortion || bSensorMismatch)
	{
		FJsonObject Entry;
		Entry.SetStringField("cameraLabel", Cam.GetActorNameOrLabel());
		Entry.SetBoolField("hasLensFile", bHasLensFile);
		Entry.SetBoolField("applyDistortionEnabled", bApplyDistortion);
		Entry.SetNumberField("cameraSensorWidthMm", CamSensorW);
		Entry.SetNumberField("lensFileSensorWidthMm", LensSensorW);
		Entry.SetBoolField("sensorDimensionMismatch", bSensorMismatch);
		BindingMismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedLensCameras", InspectedLensCameras);
Report.SetNumberField("mismatchCount", BindingMismatches.Num());
Report.SetArrayField("bindingMismatches", BindingMismatches);

if (BindingMismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LensComponent audit found {} CineCameras with missing LensFiles, disabled distortion, or filmback mismatch.", BindingMismatches.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} CineCamera ULensComponent bindings with matching filmback and lens sensor dimensions.", InspectedLensCameras);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
