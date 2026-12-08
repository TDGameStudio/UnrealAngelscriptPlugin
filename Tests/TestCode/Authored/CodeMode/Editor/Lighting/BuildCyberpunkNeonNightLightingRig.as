/**
 * @version v1
 * @summary Builds a cyberpunk neon night lighting rig with dark indigo skyfill, volumetric mist, and alternating magenta-cyan neon rect lights.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * build-cyberpunk-neon-night-lighting-rig
 */
/**
 * @begin build-cyberpunk-neon-night-lighting-rig
 * @summary Configures a dark moonlight baseline with dense volumetric fog, high-bloom PostProcess, and alternating magenta/cyan facade neon RectLights along street anchors.
 * @topic CodeMode
 */
// 1. Suppress daytime directional light into faint cold moonlight
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
for (int32 DIdx = 0; DIdx < DirLights.Num(); ++DIdx)
{
	ADirectionalLight Dir = DirLights[DIdx];
	if (Dir == nullptr) continue;
	Dir.Modify();
	Dir.SetActorRotation(FRotator(-48.0, 125.0, 0.0));
	TArray<UDirectionalLightComponent> Comps;
	Dir.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		Comps[0].SetIntensity(0.35);
		Comps[0].SetLightColor(FLinearColor(0.28, 0.42, 0.85, 1.0));
	}
}

// 2. Tune ExponentialHeightFog for humid neon-catching volumetric haze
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
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogDensity", "0.042");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "FogInscatteringColor", "(R=0.04,G=0.05,B=0.14,A=1.0)");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "bEnableVolumetricFog", "True");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "VolumetricFogScatteringDistribution", "0.65");
		CodeMode::Reflection::SetPropertyText(FogComps[0], "VolumetricFogExtinctionScale", "1.45");
	}
}

// 3. Spawn alternating magenta and cyan facade neon RectLights along NeonFacadeAnchor markers or default street corridor
TArray<AActor> FacadeAnchors;
GetAllActorsOfClassWithTag(FName("NeonFacadeAnchor"), FacadeAnchors);

TArray<FVector> NeonPositions;
TArray<FRotator> NeonRotations;
if (FacadeAnchors.Num() > 0)
{
	for (int32 AIdx = 0; AIdx < FacadeAnchors.Num(); ++AIdx)
	{
		if (FacadeAnchors[AIdx] != nullptr)
		{
			NeonPositions.Add(FacadeAnchors[AIdx].GetActorLocation());
			NeonRotations.Add(FacadeAnchors[AIdx].GetActorRotation());
		}
	}
}
else
{
	for (int32 Slot = 0; Slot < 6; ++Slot)
	{
		float64 SideSign = (Slot % 2 == 0) ? -1.0 : 1.0;
		NeonPositions.Add(FVector(float64(Slot) * 420.0, SideSign * 380.0, 290.0));
		NeonRotations.Add(FRotator(-12.0, SideSign < 0.0 ? 90.0 : -90.0, 0.0));
	}
}

int32 NeonLightsSpawned = 0;
for (int32 NIdx = 0; NIdx < NeonPositions.Num(); ++NIdx)
{
	ARectLight Neon = Cast<ARectLight>(Actor::SpawnActor(ARectLight::StaticClass(), NeonPositions[NIdx], NeonRotations[NIdx]));
	if (Neon == nullptr) continue;

	bool bMagenta = (NIdx % 2 == 0);
	FLinearColor NeonColor = bMagenta ? FLinearColor(1.0, 0.08, 0.58, 1.0) : FLinearColor(0.05, 0.92, 1.0, 1.0);
	Neon.Modify();
	Neon.SetActorLabel(bMagenta ? FString::Format("Cyberpunk_NeonMagenta_{}", NIdx) : FString::Format("Cyberpunk_NeonCyan_{}", NIdx));
	Neon.Tags.Add(FName("MoodLightingRig"));
	Neon.Tags.Add(FName("CyberpunkNeon"));

	if (Neon.RectLightComponent != nullptr)
	{
		Neon.RectLightComponent.SetIntensity(4800.0);
		Neon.RectLightComponent.SetSourceWidth(240.0);
		Neon.RectLightComponent.SetSourceHeight(85.0);
		Neon.RectLightComponent.SetAttenuationRadius(1150.0);
		Neon.RectLightComponent.SetLightColor(NeonColor);
		CodeMode::Reflection::SetPropertyText(Neon.RectLightComponent, "VolumetricScatteringIntensity", "2.4");
	}
	NeonLightsSpawned += 1;
}

// 4. PostProcess bloom and deep contrast for wet neon reflections
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
for (int32 PIdx = 0; PIdx < PPVolumes.Num(); ++PIdx)
{
	APostProcessVolume PPV = PPVolumes[PIdx];
	if (PPV == nullptr) continue;
	PPV.Modify();
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_BloomIntensity", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.BloomIntensity", "1.45");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureBias", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureBias", "-0.65");
}

FJsonObject Report;
Report.SetStringField("preset", "CyberpunkNeonNight");
Report.SetNumberField("neonRectLightsSpawned", NeonLightsSpawned);
Report.SetNumberField("fogActorsTuned", FogActors.Num());
Report.SetNumberField("postProcessVolumesTuned", PPVolumes.Num());

UE_LOGFMT(LogAngelscript, Log, "Built cyberpunk neon night rig with {} volumetric magenta/cyan RectLights.", NeonLightsSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
