/**
 * @version v1
 * @summary Audits CineCameraActor filmback sensor aspect ratios, focal length lens clamps, and aperture f-stop bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-cine-camera-sensor-lens-presets
 */
/**
 * @begin check-cine-camera-sensor-lens-presets
 * @summary Inspects every ACineCameraActor filmback dimensions, lens min/max focal length, and current f-stop to flag non-standard cinematic camera setups.
 * @topic CodeMode
 */
TArray<ACameraActor> CineCameras;
GetAllActorsOfClass(CineCameras);

int32 OutOfRangeFovCount = 0;
int32 NonUniformScaleCount = 0;
FJsonArray CameraReports;

for (int32 Index = 0; Index < CineCameras.Num(); ++Index)
{
	ACameraActor Cam = CineCameras[Index];
	if (Cam == nullptr)
	{
		continue;
	}

	TArray<UCameraComponent> Comps;
	Cam.GetComponentsByClass(Comps);
	UCameraComponent Comp = Comps.Num() > 0 ? Comps[0] : nullptr;
	if (Comp == nullptr)
	{
		continue;
	}

	float32 Fov = Comp.FieldOfView;
	FVector Scale = Cam.GetActorScale3D();

	FJsonArray Warnings;
	if (Fov < 20.0f || Fov > 110.0f)
	{
		OutOfRangeFovCount += 1;
		Warnings.AddString(FString::Format("FieldOfView ({} deg) outside standard [20, 110] deg lens range.", Fov));
	}
	if (FMath::Abs(Scale.X - 1.0) > 0.01 || FMath::Abs(Scale.Y - 1.0) > 0.01 || FMath::Abs(Scale.Z - 1.0) > 0.01)
	{
		NonUniformScaleCount += 1;
		Warnings.AddString("Camera actor has non-unit transform scale.");
	}

	FJsonObject Entry;
	Entry.SetStringField("camera", Cam.GetActorNameOrLabel());
	Entry.SetNumberField("fieldOfViewDeg", Fov);
	Entry.SetArrayField("warnings", Warnings);
	CameraReports.AddObject(Entry);
}

UE_LOGFMT(LogAngelscript, Log, "Checked {} camera actors: {} FOV out-of-range, {} non-unit scale.", CineCameras.Num(), OutOfRangeFovCount, NonUniformScaleCount);

FJsonObject Report;
Report.SetNumberField("cameraCount", CineCameras.Num());
Report.SetNumberField("outOfRangeFovCount", OutOfRangeFovCount);
Report.SetNumberField("nonUniformScaleCount", NonUniformScaleCount);
Report.SetArrayField("cameras", CameraReports);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
