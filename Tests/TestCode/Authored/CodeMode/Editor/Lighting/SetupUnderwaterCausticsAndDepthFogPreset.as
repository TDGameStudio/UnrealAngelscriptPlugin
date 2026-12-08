/**
 * @version v1
 * @summary Applies an underwater caustics and depth-absorption fog lighting preset with teal volumetric shafts and chromatic aberration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * setup-underwater-caustics-and-depth-fog-preset
 */
/**
 * @begin setup-underwater-caustics-and-depth-fog-preset
 * @summary Configures steep cyan-filtered caustic light functions, submerged volumetric depth-extinction fog, and underwater PostProcess volume optics below a target water surface elevation.
 * @topic CodeMode
 */
const float64 WaterSurfaceZ = 1200.0;
const FString CausticLightFuncPath = "/Game/Materials/LightFunctions/M_LF_UnderwaterCaustics.M_LF_UnderwaterCaustics";

int32 CausticLightsConfigured = 0;
int32 VolumetricFogUpdated = 0;
int32 SubmergedVolumesUpdated = 0;
int32 SkippedAboveWaterVolumes = 0;

// 1. Steep overhead surface light with animated caustics LightFunction and volumetric shafts
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
for (int32 DIdx = 0; DIdx < DirLights.Num(); ++DIdx)
{
	ADirectionalLight Dir = DirLights[DIdx];
	if (Dir == nullptr) continue;
	Dir.Modify();
	Dir.SetActorRotation(FRotator(-82.0, 40.0, 0.0));
	TArray<UDirectionalLightComponent> Comps;
	Dir.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		Comps[0].SetIntensity(4.2);
		Comps[0].SetLightColor(FLinearColor(0.24, 0.84, 0.88, 1.0));
		CodeMode::Reflection::SetPropertyText(Comps[0], "VolumetricScatteringIntensity", "3.2");
		CodeMode::Reflection::SetPropertyText(Comps[0], "bEnableLightShaftBloom", "True");
		CodeMode::Reflection::SetPropertyText(Comps[0], "LightFunctionMaterial", CausticLightFuncPath);
		CodeMode::Reflection::SetPropertyText(Comps[0], "LightFunctionScale", "(X=480.0,Y=480.0,Z=480.0)");
		CodeMode::Reflection::SetPropertyText(Comps[0], "LightFunctionFadeDistance", "8500.0");
		CausticLightsConfigured += 1;
	}
}

// 2. Dense teal underwater visibility extinction anchored to WaterSurfaceZ
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);
for (int32 FIdx = 0; FIdx < FogActors.Num(); ++FIdx)
{
	AExponentialHeightFog Fog = FogActors[FIdx];
	if (Fog == nullptr) continue;
	Fog.Modify();
	FVector FogLoc = Fog.GetActorLocation();
	Fog.SetActorLocation(FVector(FogLoc.X, FogLoc.Y, WaterSurfaceZ - 150.0));
	TArray<UExponentialHeightFogComponent> FogComps;
	Fog.GetComponentsByClass(FogComps);
	if (FogComps.Num() > 0 && FogComps[0] != nullptr)
	{
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogDensity", "0.095");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogHeightFalloff", "0.02");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogInscatteringColor", "(R=0.04,G=0.28,B=0.34,A=1.0)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogMaxOpacity", "0.98");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "bEnableVolumetricFog", "True");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "VolumetricFogScatteringDistribution", "0.65");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "VolumetricFogAlbedo", "(R=48,G=190,B=210,A=255)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "VolumetricFogExtinctionScale", "2.4");
		VolumetricFogUpdated += 1;
	}
}

// 3. Apply underwater lens distortion only to PostProcessVolumes below WaterSurfaceZ or marked unbound
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
FJsonArray UpdatedVolumeNames;
for (int32 PIdx = 0; PIdx < PPVolumes.Num(); ++PIdx)
{
	APostProcessVolume PPV = PPVolumes[PIdx];
	if (PPV == nullptr) continue;

	FString UnboundText = CodeMode::Reflection::GetPropertyText(PPV, "bUnbound");
	bool bIsSubmerged = (PPV.GetActorLocation().Z <= WaterSurfaceZ) || (UnboundText == "True");
	if (!bIsSubmerged)
	{
		SkippedAboveWaterVolumes += 1;
		continue;
	}

	PPV.Modify();
	CodeMode::Reflection::SetPropertyText(PPV, "BlendRadius", "240.0");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_SceneFringeIntensity", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.SceneFringeIntensity", "1.35");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_ColorGain", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.ColorGain", "(X=0.62,Y=0.96,Z=1.08,W=1.0)");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_VignetteIntensity", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.VignetteIntensity", "0.62");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_DepthOfFieldFocalDistance", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.DepthOfFieldFocalDistance", "950.0");
	UpdatedVolumeNames.AddString(PPV.GetActorNameOrLabel());
	SubmergedVolumesUpdated += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "UnderwaterCausticsDepthFog");
Report.SetNumberField("waterSurfaceZ", WaterSurfaceZ);
Report.SetStringField("causticLightFunction", CausticLightFuncPath);
Report.SetNumberField("causticLightsConfigured", CausticLightsConfigured);
Report.SetNumberField("volumetricFogUpdated", VolumetricFogUpdated);
Report.SetNumberField("submergedVolumesUpdated", SubmergedVolumesUpdated);
Report.SetNumberField("skippedAboveWaterVolumes", SkippedAboveWaterVolumes);
Report.SetArrayField("updatedVolumeNames", UpdatedVolumeNames);

UE_LOGFMT(LogAngelscript, Log, "Applied underwater caustics preset at Z={} ({} lights, {} volumetric fog, {} submerged PPVs).", WaterSurfaceZ, CausticLightsConfigured, VolumetricFogUpdated, SubmergedVolumesUpdated);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
