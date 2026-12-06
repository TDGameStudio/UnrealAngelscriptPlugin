/**
 * @version v1
 * @summary Validates USD-imported light intensities and CineCamera focal/sensor dimensions for meters-versus-centimeters unit scale conversion errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * validate-usd-light-intensity-and-camera-unit-scale
 */
/**
 * @begin validate-usd-light-intensity-and-camera-unit-scale
 * @summary Scans level lights and CineCamera actors tagged or prefixed for USD import to flag 100x unit-scale anomalies in intensity, attenuation, and sensor size.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for USD light and camera unit audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

const float32 MinPlausibleAttenuationCm = 15.0f;
const float32 MaxPlausibleIntensity = 500000.0f;
const float32 MinSensorWidthMm = 4.0f;
const float32 MaxSensorWidthMm = 70.0f;

int32 UsdLightsChecked = 0;
int32 UsdCamerasChecked = 0;
FJsonArray LightAnomalies;
FJsonArray CameraAnomalies;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString Label = Actor.GetActorNameOrLabel();
	bool bIsUsdScoped = Actor.ActorHasTag(n"USD") || Label.StartsWith("USD_") || Label.Contains("UsdStage");
	if (!bIsUsdScoped)
	{
		continue;
	}

	FVector ActorScale = Actor.GetActorScale3D();
	bool bHas100xScale = Math::Abs(ActorScale.X - 100.0) < 0.5 || Math::Abs(ActorScale.X - 0.01) < 0.001;

	TArray<ULightComponent> Lights;
	Actor.GetComponentsByClass(ULightComponent::StaticClass(), Lights);
	for (int32 LightIdx = 0; LightIdx < Lights.Num(); ++LightIdx)
	{
		ULightComponent LightComp = Lights[LightIdx];
		UsdLightsChecked += 1;
		float32 Intensity = LightComp.Intensity;
		ULocalLightComponent LocalLight = Cast<ULocalLightComponent>(LightComp);
		float32 AttenRadius = LocalLight != nullptr ? LocalLight.AttenuationRadius : 0.0f;

		bool bBadAtten = LocalLight != nullptr && AttenRadius > 0.0f && AttenRadius < MinPlausibleAttenuationCm;
		bool bBadIntensity = Intensity > MaxPlausibleIntensity || Intensity <= 0.001f;

		if (bBadAtten || bBadIntensity || bHas100xScale)
		{
			FJsonObject Issue;
			Issue.SetStringField("actorLabel", Label);
			Issue.SetStringField("component", LightComp.GetName());
			Issue.SetNumberField("intensity", Intensity);
			Issue.SetNumberField("attenuationRadiusCm", AttenRadius);
			Issue.SetNumberField("scaleX", ActorScale.X);
			Issue.SetBoolField("suspectedMeterToCmError", bBadAtten || bHas100xScale);
			LightAnomalies.AddObject(Issue);
		}
	}

	TArray<UCineCameraComponent> Cameras;
	Actor.GetComponentsByClass(UCineCameraComponent::StaticClass(), Cameras);
	for (int32 CamIdx = 0; CamIdx < Cameras.Num(); ++CamIdx)
	{
		UCineCameraComponent CamComp = Cameras[CamIdx];
		UsdCamerasChecked += 1;
		float32 SensorW = CamComp.Filmback.SensorWidth;
		float32 FocalLen = CamComp.CurrentFocalLength;

		bool bBadSensor = SensorW < MinSensorWidthMm || SensorW > MaxSensorWidthMm;
		bool bBadFocal = FocalLen < 4.0f || FocalLen > 600.0f;

		if (bBadSensor || bBadFocal || bHas100xScale)
		{
			FJsonObject CamIssue;
			CamIssue.SetStringField("actorLabel", Label);
			CamIssue.SetNumberField("sensorWidthMm", SensorW);
			CamIssue.SetNumberField("focalLengthMm", FocalLen);
			CamIssue.SetNumberField("scaleX", ActorScale.X);
			CameraAnomalies.AddObject(CamIssue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("usdLightsChecked", UsdLightsChecked);
Report.SetNumberField("usdCamerasChecked", UsdCamerasChecked);
Report.SetNumberField("lightAnomalyCount", LightAnomalies.Num());
Report.SetNumberField("cameraAnomalyCount", CameraAnomalies.Num());
Report.SetArrayField("lightAnomalies", LightAnomalies);
Report.SetArrayField("cameraAnomalies", CameraAnomalies);

if (LightAnomalies.Num() > 0 || CameraAnomalies.Num() > 0)
{
	Warning(f"USD unit-scale audit found {LightAnomalies.Num()} light anomalies and {CameraAnomalies.Num()} camera anomalies.");
}
else
{
	Log(f"USD unit-scale audit passed: {UsdLightsChecked} lights and {UsdCamerasChecked} CineCameras within valid physical ranges.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
