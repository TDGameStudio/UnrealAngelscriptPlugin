/**
 * @version v1
 * @summary Applies a one-shot Golden Hour exterior mood preset across DirectionalLight, SkyAtmosphere, ExponentialHeightFog, and PostProcessVolume.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * apply-golden-hour-exterior-light-fog-preset
 */
/**
 * @begin apply-golden-hour-exterior-light-fog-preset
 * @summary Configures a low-elevation warm sun, golden atmospheric scattering, hazy horizon height fog, and cinematic PostProcess color grading for Golden Hour scenes.
 * @topic CodeMode
 */
int32 ConfiguredLights = 0;
int32 ConfiguredFogActors = 0;
int32 ConfiguredSkyAtmospheres = 0;
int32 ConfiguredPostVolumes = 0;

// 1. Directional sun: low 9-degree grazing elevation, warm 3400K amber-gold tint
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
ADirectionalLight SunActor = DirLights.Num() > 0 ? DirLights[0] : Cast<ADirectionalLight>(Actor::SpawnActor(ADirectionalLight::StaticClass(), FVector(0.0, 0.0, 600.0), FRotator(-9.0, 238.0, 0.0)));
if (SunActor != nullptr)
{
	SunActor.Modify();
	SunActor.SetActorRotation(FRotator(-9.0, 238.0, 0.0));
	TArray<UDirectionalLightComponent> DirComps;
	SunActor.GetComponentsByClass(DirComps);
	if (DirComps.Num() > 0 && DirComps[0] != nullptr)
	{
		DirComps[0].SetIntensity(8.5);
		DirComps[0].SetLightColor(FLinearColor(1.0, 0.68, 0.36, 1.0));
		CodeMode::Reflection::SetPropertyText(DirComps[0], "bUseTemperature", "True");
		CodeMode::Reflection::SetPropertyText(DirComps[0], "Temperature", "3400.0");
		CodeMode::Reflection::SetPropertyText(DirComps[0], "bAtmosphereSunLight", "True");
		CodeMode::Reflection::SetPropertyText(DirComps[0], "bEnableLightShaftOcclusion", "True");
		CodeMode::Reflection::SetPropertyText(DirComps[0], "bEnableLightShaftBloom", "True");
		ConfiguredLights += 1;
	}
}

// 2. SkyAtmosphere: enhanced Rayleigh & Mie golden horizon glow
TArray<ASkyAtmosphere> Skies;
GetAllActorsOfClass(Skies);
for (int32 SIdx = 0; SIdx < Skies.Num(); ++SIdx)
{
	ASkyAtmosphere Sky = Skies[SIdx];
	if (Sky == nullptr) continue;
	Sky.Modify();
	TArray<USkyAtmosphereComponent> SkyComps;
	Sky.GetComponentsByClass(SkyComps);
	if (SkyComps.Num() > 0 && SkyComps[0] != nullptr)
	{
		CodeMode::Reflection::SetPropertyText(SkyComps[0], "MieScatteringScale", "0.0085");
		CodeMode::Reflection::SetPropertyText(SkyComps[0], "MieAnisotropy", "0.86");
		CodeMode::Reflection::SetPropertyText(SkyComps[0], "RayleighScatteringScale", "0.042");
		ConfiguredSkyAtmospheres += 1;
	}
}

// 3. ExponentialHeightFog: warm golden inscattering and directional sun bloom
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
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogDensity", "0.018");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogHeightFalloff", "0.18");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogInscatteringColor", "(R=0.85,G=0.52,B=0.28,A=1.0)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "DirectionalInscatteringColor", "(R=1.0,G=0.66,B=0.30,A=1.0)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "DirectionalInscatteringExponent", "5.5");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "bEnableVolumetricFog", "True");
		ConfiguredFogActors += 1;
	}
}

// 4. PostProcessVolume: warm highlights, subtle bloom, balanced EV100 exposure
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
for (int32 PIdx = 0; PIdx < PPVolumes.Num(); ++PIdx)
{
	APostProcessVolume PPV = PPVolumes[PIdx];
	if (PPV == nullptr) continue;
	PPV.Modify();
	CodeMode::Reflection::SetPropertyText(PPV, "bUnbound", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_WhiteTemp", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.WhiteTemp", "7200.0");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_BloomIntensity", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.BloomIntensity", "0.85");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureBias", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureBias", "0.25");
	ConfiguredPostVolumes += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "GoldenHourExterior");
Report.SetNumberField("sunPitchDeg", -9.0);
Report.SetNumberField("sunColorTempK", 3400.0);
Report.SetNumberField("configuredLights", ConfiguredLights);
Report.SetNumberField("configuredSkyAtmospheres", ConfiguredSkyAtmospheres);
Report.SetNumberField("configuredFogActors", ConfiguredFogActors);
Report.SetNumberField("configuredPostVolumes", ConfiguredPostVolumes);

UE_LOGFMT(LogAngelscript, Log, "Applied Golden Hour preset: {} sun, {} sky, {} fog, {} post-process volumes.", ConfiguredLights, ConfiguredSkyAtmospheres, ConfiguredFogActors, ConfiguredPostVolumes);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
