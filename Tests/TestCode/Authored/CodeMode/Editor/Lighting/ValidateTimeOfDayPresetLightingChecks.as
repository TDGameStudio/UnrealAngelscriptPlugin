/**
 * @version v1
 * @summary Validates Time-of-Day lighting rig coherence across sun pitch, color temperature, skylight intensity, and auto-exposure bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * validate-time-of-day-preset-lighting-checks
 */
/**
 * @begin validate-time-of-day-preset-lighting-checks
 * @summary Infers the level Time-of-Day phase from primary sun pitch and cross-checks directional Kelvin, skylight intensity, and unbound PostProcess exposure EV100.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

TArray<APostProcessVolume> PostVolumes;
GetAllActorsOfClass(PostVolumes);

FString DetectedPhase = "Unknown";
float SunPitch = 0.0f;
float SunTemp = 6500.0f;
float SunIntensity = 0.0f;
bool bHasPrimarySun = false;

for (int32 Index = 0; Index < DirLights.Num(); ++Index)
{
	ADirectionalLight DirActor = DirLights[Index];
	if (DirActor == nullptr || DirActor.IsHidden())
	{
		continue;
	}
	UDirectionalLightComponent Comp = Cast<UDirectionalLightComponent>(DirActor.LightComponent);
	if (Comp == nullptr || !Comp.bAtmosphereSunLight)
	{
		continue;
	}

	bHasPrimarySun = true;
	SunPitch = DirActor.GetActorRotation().Pitch;
	SunTemp = Comp.Temperature;
	SunIntensity = Comp.Intensity;

	if (SunPitch < -40.0f)
	{
		DetectedPhase = "Noon";
	}
	else if (SunPitch < -10.0f)
	{
		DetectedPhase = "GoldenHour";
	}
	else if (SunPitch <= 5.0f)
	{
		DetectedPhase = "Twilight";
	}
	else
	{
		DetectedPhase = "Night";
	}
	break;
}

float MinEV100 = 0.0f;
float MaxEV100 = 0.0f;
bool bFoundUnboundPPV = false;
for (int32 Idx = 0; Idx < PostVolumes.Num(); ++Idx)
{
	APostProcessVolume PPV = PostVolumes[Idx];
	if (PPV != nullptr && PPV.bUnbound && PPV.bEnabled)
	{
		bFoundUnboundPPV = true;
		MinEV100 = Reflection::GetEditorPropertyFloat(PPV, "Settings.AutoExposureMinBrightness");
		MaxEV100 = Reflection::GetEditorPropertyFloat(PPV, "Settings.AutoExposureMaxBrightness");
		break;
	}
}

FJsonArray Mismatches;
if (!bHasPrimarySun)
{
	Mismatches.AddString("No active atmosphere-linked DirectionalLight found to establish Time-of-Day.");
}
else
{
	if (DetectedPhase == "Noon" && SunTemp < 4800.0f)
	{
		Mismatches.AddString(FString::Format("Noon sun angle ({} deg) paired with overly warm Kelvin ({}K).", SunPitch, SunTemp));
	}
	if (DetectedPhase == "GoldenHour" && SunTemp > 5800.0f)
	{
		Mismatches.AddString(FString::Format("GoldenHour sun angle ({} deg) paired with cold midday Kelvin ({}K).", SunPitch, SunTemp));
	}
	if (DetectedPhase == "Night" && SunIntensity > 2.0f)
	{
		Mismatches.AddString(FString::Format("Night sun angle ({} deg) still has daytime intensity ({} lux).", SunPitch, SunIntensity));
	}
	if (bFoundUnboundPPV && DetectedPhase == "Night" && MinEV100 > 2.0f)
	{
		Mismatches.AddString(FString::Format("Night lighting paired with bright AutoExposureMinBrightness ({} EV100).", MinEV100));
	}
}

UE_LOGFMT(LogAngelscript, Log, "Time-of-Day consistency audit: phase={}, sunPitch={}, mismatches={}.", DetectedPhase, SunPitch, Mismatches.Num());

FJsonObject Report;
Report.SetStringField("detectedPhase", DetectedPhase);
Report.SetNumberField("sunPitch", SunPitch);
Report.SetNumberField("sunTemperature", SunTemp);
Report.SetNumberField("sunIntensity", SunIntensity);
Report.SetBoolField("foundUnboundPostProcess", bFoundUnboundPPV);
Report.SetNumberField("autoExposureMinEV100", MinEV100);
Report.SetNumberField("autoExposureMaxEV100", MaxEV100);
Report.SetArrayField("mismatches", Mismatches);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
