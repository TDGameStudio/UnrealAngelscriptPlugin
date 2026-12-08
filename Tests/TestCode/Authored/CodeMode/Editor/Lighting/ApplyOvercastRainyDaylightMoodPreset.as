/**
 * @version v1
 * @summary Applies an overcast rainy daylight lighting preset with diffused skylight dominance, misty grey fog, and desaturated cool grading.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * apply-overcast-rainy-daylight-mood-preset
 */
/**
 * @begin apply-overcast-rainy-daylight-mood-preset
 * @summary Softens directional sun intensity with wide source angle, boosts cool overcast SkyLight fill, thickens misty distance fog, and desaturates PostProcess tones.
 * @topic CodeMode
 */
int32 SunAdjusted = 0;
int32 SkyAdjusted = 0;
int32 FogAdjusted = 0;
int32 PostAdjusted = 0;

// 1. Soft diffused sun behind dense cloud deck (large source angle for soft penumbra)
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
for (int32 DIdx = 0; DIdx < DirLights.Num(); ++DIdx)
{
	ADirectionalLight Dir = DirLights[DIdx];
	if (Dir == nullptr) continue;
	Dir.Modify();
	Dir.SetActorRotation(FRotator(-62.0, 145.0, 0.0));
	TArray<UDirectionalLightComponent> Comps;
	Dir.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		Comps[0].SetIntensity(1.85);
		Comps[0].SetLightColor(FLinearColor(0.76, 0.83, 0.90, 1.0));
		CodeMode::Reflection::SetPropertyText(Comps[0], "LightSourceAngle", "6.5");
		SunAdjusted += 1;
	}
}

// 2. Elevated cool diffuse SkyLight carrying primary ambient illumination
TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);
for (int32 SIdx = 0; SIdx < SkyLights.Num(); ++SIdx)
{
	ASkyLight Sky = SkyLights[SIdx];
	if (Sky == nullptr) continue;
	Sky.Modify();
	TArray<USkyLightComponent> SkyComps;
	Sky.GetComponentsByClass(SkyComps);
	if (SkyComps.Num() > 0 && SkyComps[0] != nullptr)
	{
		SkyComps[0].SetIntensity(1.65);
		SkyComps[0].SetLightColor(FLinearColor(0.72, 0.80, 0.88, 1.0));
		CodeMode::Reflection::SetPropertyText(SkyComps[0], "bRealTimeCapture", "True");
		SkyAdjusted += 1;
	}
}

// 3. Misty grey rain haze in ExponentialHeightFog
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
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogDensity", "0.036");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogHeightFalloff", "0.12");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogInscatteringColor", "(R=0.46,G=0.52,B=0.58,A=1.0)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "StartDistance", "350.0");
		FogAdjusted += 1;
	}
}

// 4. Cool desaturated PostProcess look
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
for (int32 PIdx = 0; PIdx < PPVolumes.Num(); ++PIdx)
{
	APostProcessVolume PPV = PPVolumes[PIdx];
	if (PPV == nullptr) continue;
	PPV.Modify();
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_WhiteTemp", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.WhiteTemp", "5600.0");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_ColorSaturation", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.ColorSaturation", "(X=0.78,Y=0.80,Z=0.84,W=1.0)");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureBias", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureBias", "-0.15");
	PostAdjusted += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "OvercastRainyDaylight");
Report.SetNumberField("sunAdjusted", SunAdjusted);
Report.SetNumberField("skyAdjusted", SkyAdjusted);
Report.SetNumberField("fogAdjusted", FogAdjusted);
Report.SetNumberField("postProcessAdjusted", PostAdjusted);

UE_LOGFMT(LogAngelscript, Log, "Applied overcast rainy preset ({} sun, {} sky, {} fog, {} post-process volumes).", SunAdjusted, SkyAdjusted, FogAdjusted, PostAdjusted);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
