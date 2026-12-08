/**
 * @version v1
 * @summary Configures a harsh desert midday lighting rig with steep high-lux sun, warm dust haze fog, and high-EV exposure compensation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * configure-desert-harsh-midday-lighting-rig
 */
/**
 * @begin configure-desert-harsh-midday-lighting-rig
 * @summary Sets a razor-sharp 74-degree overhead desert sun with tight shadow cascades, dusty SkyAtmosphere Mie scattering, warm sand-albedo SkyLight bounce, ochre height fog, and sunny-16 exposure clamp.
 * @topic CodeMode
 */
const float64 SunPitchDeg = -74.0;
const float64 SunYawDeg = 195.0;
const float64 ShadowLengthRatio = 1.0 / FMath::Tan(FMath::DegreesToRadians(74.0));

int32 SunConfigured = 0;
int32 AtmosphereConfigured = 0;
int32 FogConfigured = 0;
int32 PostConfigured = 0;

// 1. High-lux overhead desert sun with crisp shadow edges (narrow source angle)
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
for (int32 DIdx = 0; DIdx < DirLights.Num(); ++DIdx)
{
	ADirectionalLight Dir = DirLights[DIdx];
	if (Dir == nullptr) continue;
	Dir.Modify();
	Dir.SetActorRotation(FRotator(SunPitchDeg, SunYawDeg, 0.0));
	TArray<UDirectionalLightComponent> Comps;
	Dir.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		Comps[0].SetIntensity(14.0);
		Comps[0].SetLightColor(FLinearColor(1.0, 0.96, 0.88, 1.0));
		CodeMode::Reflection::SetPropertyText(Comps[0], "LightSourceAngle", "0.53");
		CodeMode::Reflection::SetPropertyText(Comps[0], "DynamicShadowCascades", "4");
		CodeMode::Reflection::SetPropertyText(Comps[0], "DynamicShadowDistanceMovableLight", "24000.0");
		CodeMode::Reflection::SetPropertyText(Comps[0], "CascadeDistributionExponent", "2.6");
		SunConfigured += 1;
	}
}

// 2. Desert dust Mie scattering and warm sand ground albedo on SkyAtmosphere
TArray<ASkyAtmosphere> SkyAtmosActors;
GetAllActorsOfClass(SkyAtmosActors);
for (int32 AIdx = 0; AIdx < SkyAtmosActors.Num(); ++AIdx)
{
	ASkyAtmosphere Atmos = SkyAtmosActors[AIdx];
	if (Atmos == nullptr) continue;
	Atmos.Modify();
	TArray<USkyAtmosphereComponent> AtmosComps;
	Atmos.GetComponentsByClass(AtmosComps);
	if (AtmosComps.Num() > 0 && AtmosComps[0] != nullptr)
	{
		CodeMode::Reflection::SetPropertyText(AtmosComps[0], "GroundAlbedo", "(R=196,G=162,B=112,A=255)");
		CodeMode::Reflection::SetPropertyText(AtmosComps[0], "MieScatteringScale", "0.011");
		CodeMode::Reflection::SetPropertyText(AtmosComps[0], "MieAnisotropy", "0.84");
		CodeMode::Reflection::SetPropertyText(AtmosComps[0], "MieExponentialDistribution", "1.6");
		AtmosphereConfigured += 1;
	}
}

// 3. Warm ochre dust-haze distance fog
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);
for (int32 FIdx = 0; FIdx < FogActors.Num(); ++FIdx)
{
	AExponentialHeightFog Fog = FogActors[FIdx];
	if (Fog == nullptr) continue;
	Fog.Modify();
	TArray<UExponentialHeightFogComponent> FogComps;
	Fog.GetComponentsByClass(FogComps);
	if (FogComps.Num() > 0 && FogComps[0] != nullptr)
	{
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogDensity", "0.012");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogHeightFalloff", "0.28");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogInscatteringColor", "(R=0.86,G=0.73,B=0.52,A=1.0)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "StartDistance", "1200.0");
		FogConfigured += 1;
	}
}

// 4. Sunny-16 high-EV exposure and warm contrast lift to prevent sand highlight clipping
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
for (int32 PIdx = 0; PIdx < PPVolumes.Num(); ++PIdx)
{
	APostProcessVolume PPV = PPVolumes[PIdx];
	if (PPV == nullptr) continue;
	PPV.Modify();
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureMinBrightness", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureMinBrightness", "1.0");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureMaxBrightness", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureMaxBrightness", "4.0");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureBias", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureBias", "-0.45");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_ColorContrast", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.ColorContrast", "(X=1.08,Y=1.06,Z=1.02,W=1.0)");
	PostConfigured += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "DesertHarshMidday");
Report.SetNumberField("sunIntensityLux", 14.0);
Report.SetNumberField("sunPitchDeg", SunPitchDeg);
Report.SetNumberField("shadowLengthRatio", ShadowLengthRatio);
Report.SetNumberField("sunConfigured", SunConfigured);
Report.SetNumberField("atmosphereConfigured", AtmosphereConfigured);
Report.SetNumberField("fogConfigured", FogConfigured);
Report.SetNumberField("postConfigured", PostConfigured);

UE_LOGFMT(LogAngelscript, Log, "Configured harsh desert midday rig ({} sun at 14 lux, {} sky atmosphere, {} dust fog, {} PPVs).", SunConfigured, AtmosphereConfigured, FogConfigured, PostConfigured);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
