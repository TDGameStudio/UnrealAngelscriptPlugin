/**
 * @version v1
 * @summary Audits CineCameraActor filmback sensor aspect ratios, focal length lens clamps, and aperture f-stop bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-cine-camera-sensor-and-lens-presets
 */
/**
 * @begin audit-cine-camera-sensor-and-lens-presets
 * @summary Inspects every ACineCameraActor filmback dimensions, lens min/max focal length, and current f-stop to flag non-standard cinematic camera setups.
 * @topic CodeMode
 */
TArray<ACineCameraActor> CineCameras;
GetAllActorsOfClass(CineCameras);

int32 OutOfRangeFocalCount = 0;
int32 ExtremeApertureCount = 0;
int32 NonStandardAspectCount = 0;
FJsonArray CameraReports;

for (int32 Index = 0; Index < CineCameras.Num(); ++Index)
{
	ACineCameraActor Cam = CineCameras[Index];
	if (Cam == nullptr)
	{
		continue;
	}

	UCineCameraComponent Comp = Cam.GetCineCameraComponent();
	if (Comp == nullptr)
	{
		continue;
	}

	float SensorW = Comp.Filmback.SensorWidth;
	float SensorH = Comp.Filmback.SensorHeight;
	float AspectRatio = SensorH > 0.01f ? (SensorW / SensorH) : 0.0f;
	float FocalLength = Comp.CurrentFocalLength;
	float MinFocal = Comp.LensSettings.MinFocalLength;
	float MaxFocal = Comp.LensSettings.MaxFocalLength;
	float Aperture = Comp.CurrentAperture;

	FJsonArray Warnings;
	if (FocalLength < MinFocal || FocalLength > MaxFocal)
	{
		OutOfRangeFocalCount += 1;
		Warnings.AddString(f"CurrentFocalLength ({FocalLength} mm) outside lens range [{MinFocal}, {MaxFocal}].");
	}
	if (Aperture < 1.2f || Aperture > 22.0f)
	{
		ExtremeApertureCount += 1;
		Warnings.AddString(f"CurrentAperture (f/{Aperture}) outside cinematic [f/1.2, f/22] range.");
	}
	if (AspectRatio < 1.3f || AspectRatio > 2.45f)
	{
		NonStandardAspectCount += 1;
		Warnings.AddString(f"Sensor aspect ratio ({AspectRatio}) outside standard [1.33, 2.39] filmback ratios.");
	}

	FJsonObject Entry;
	Entry.SetStringField("camera", Cam.GetActorNameOrLabel());
	Entry.SetNumberField("sensorWidthMm", SensorW);
	Entry.SetNumberField("sensorHeightMm", SensorH);
	Entry.SetNumberField("aspectRatio", AspectRatio);
	Entry.SetNumberField("focalLengthMm", FocalLength);
	Entry.SetNumberField("apertureFStop", Aperture);
	Entry.SetArrayField("warnings", Warnings);
	CameraReports.AddObject(Entry);
}

Log(f"Audited {CineCameras.Num()} CineCameraActors: {OutOfRangeFocalCount} focal clamps, {ExtremeApertureCount} extreme f-stops, {NonStandardAspectCount} odd aspects.");

FJsonObject Report;
Report.SetNumberField("cineCameraCount", CineCameras.Num());
Report.SetNumberField("outOfRangeFocalCount", OutOfRangeFocalCount);
Report.SetNumberField("extremeApertureCount", ExtremeApertureCount);
Report.SetNumberField("nonStandardAspectCount", NonStandardAspectCount);
Report.SetArrayField("cameras", CameraReports);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
