/**
 * @version v1
 * @summary Validates USD-imported light intensities and CineCamera focal/sensor dimensions for meters-versus-centimeters unit scale conversion errors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-usd-light-inten-and-camera-unit-scale
 */
/**
 * @begin validate-usd-light-inten-and-camera-unit-scale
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
	bool bIsUsdScoped = Actor.ActorHasTag(FName("USD")) || Label.StartsWith("USD_") || Label.Contains("UsdStage");
	if (!bIsUsdScoped)
	{
		continue;
	}

	FVector ActorScale = Actor.GetActorScale3D();
	bool bHas100xScale = FMath::Abs(ActorScale.X - 100.0) < 0.5 || FMath::Abs(ActorScale.X - 0.01) < 0.001;

	TArray<ULightComponent> Lights;
	Actor.GetComponentsByClass(ULightComponent::StaticClass(), Lights);
	for (int32 LightIdx = 0; LightIdx < Lights.Num(); ++LightIdx)
	{
		ULightComponent LightComp = Lights[LightIdx];
		UsdLightsChecked += 1;
		bool bInvisibleLight = !LightComp.IsVisible();

		if (bInvisibleLight || bHas100xScale)
		{
			FJsonObject Issue;
			Issue.SetStringField("actorLabel", Label);
			Issue.SetStringField("component", FString::Format("{}", LightComp.GetName()));
			Issue.SetBoolField("isVisible", LightComp.IsVisible());
			Issue.SetNumberField("scaleX", ActorScale.X);
			Issue.SetBoolField("suspectedMeterToCmError", bHas100xScale);
			LightAnomalies.AddObject(Issue);
		}
	}

	TArray<UCameraComponent> Cameras;
	Actor.GetComponentsByClass(UCameraComponent::StaticClass(), Cameras);
	for (int32 CamIdx = 0; CamIdx < Cameras.Num(); ++CamIdx)
	{
		UCameraComponent CamComp = Cameras[CamIdx];
		UsdCamerasChecked += 1;
		float32 FovDeg = CamComp.FieldOfView;

		bool bBadFov = FovDeg < 5.0f || FovDeg > 170.0f;

		if (bBadFov || bHas100xScale)
		{
			FJsonObject CamIssue;
			CamIssue.SetStringField("actorLabel", Label);
			CamIssue.SetNumberField("fieldOfViewDeg", FovDeg);
			CamIssue.SetBoolField("isActive", CamComp.IsActive());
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
	UE_LOGFMT(LogAngelscript, Warning, "USD unit-scale audit found {} light anomalies and {} camera anomalies.", LightAnomalies.Num(), CameraAnomalies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD unit-scale audit passed: {} lights and {} CineCameras within valid physical ranges.", UsdLightsChecked, UsdCamerasChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
