/**
 * @version v1
 * @summary Applies an arctic blue-hour twilight preset with grazing horizon light, crisp frost fog, and overhead emerald-violet aurora area lights.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * apply-arctic-twilight-aurora-lighting-preset
 */
/**
 * @begin apply-arctic-twilight-aurora-lighting-preset
 * @summary Configures a sub-horizon polar sun, deep sapphire SkyLight fill, icy blue fog, and overhead aurora RectLights casting subtle green and violet snow tints.
 * @topic CodeMode
 */
// 1. Grazing polar twilight directional sun just above the horizon
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
for (int32 DIdx = 0; DIdx < DirLights.Num(); ++DIdx)
{
	ADirectionalLight Dir = DirLights[DIdx];
	if (Dir == nullptr) continue;
	Dir.Modify();
	Dir.SetActorRotation(FRotator(-4.5, 310.0, 0.0));
	TArray<UDirectionalLightComponent> Comps;
	Dir.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		Comps[0].SetIntensity(1.15);
		Comps[0].SetLightColor(FLinearColor(0.54, 0.72, 1.0, 1.0));
	}
}

// 2. Cold polar twilight SkyLight
TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);
for (int32 SIdx = 0; SIdx < SkyLights.Num(); ++SIdx)
{
	ASkyLight Sky = SkyLights[SIdx];
	if (Sky == nullptr) continue;
	Sky.Modify();
	TArray<USkyLightComponent> Comps;
	Sky.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		Comps[0].SetIntensity(0.75);
		Comps[0].SetLightColor(FLinearColor(0.24, 0.44, 0.78, 1.0));
	}
}

// 3. Crisp arctic ice-mist ExponentialHeightFog
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);
for (int32 FIdx = 0; FIdx < FogActors.Num(); ++FIdx)
{
	AExponentialHeightFog Fog = FogActors[FIdx];
	if (Fog == nullptr) continue;
	Fog.Modify();
	TArray<UExponentialHeightFogComponent> Comps;
	Fog.GetComponentsByClass(Comps);
	if (Comps.Num() > 0 && Comps[0] != nullptr)
	{
		CodeMode::Reflection::SetPropertyText(Comps[0], "FogDensity", "0.022");
		CodeMode::Reflection::SetPropertyText(Comps[0], "FogInscatteringColor", "(R=0.14,G=0.28,B=0.48,A=1.0)");
		CodeMode::Reflection::SetPropertyText(Comps[0], "bEnableVolumetricFog", "True");
	}
}

// 4. Overhead broad aurora ribbon RectLights casting subtle emerald & violet sheen onto snowfields
TArray<FVector> AuroraPositions;
TArray<FLinearColor> AuroraColors;
AuroraPositions.Add(FVector(-1200.0, 400.0, 1800.0));
AuroraColors.Add(FLinearColor(0.14, 0.96, 0.56, 1.0));
AuroraPositions.Add(FVector(0.0, 600.0, 1950.0));
AuroraColors.Add(FLinearColor(0.22, 0.88, 0.76, 1.0));
AuroraPositions.Add(FVector(1200.0, 350.0, 1850.0));
AuroraColors.Add(FLinearColor(0.58, 0.24, 0.96, 1.0));

int32 AuroraLightsSpawned = 0;
for (int32 AIdx = 0; AIdx < AuroraPositions.Num(); ++AIdx)
{
	ARectLight Ribbon = Cast<ARectLight>(Actor::SpawnActor(ARectLight::StaticClass(), AuroraPositions[AIdx], FRotator(-78.0, 0.0, 0.0)));
	if (Ribbon == nullptr) continue;
	Ribbon.Modify();
	Ribbon.SetActorLabel(FString::Format("Arctic_AuroraRibbonLight_{}", AIdx));
	Ribbon.Tags.Add(FName("MoodLightingRig"));
	Ribbon.Tags.Add(FName("ArcticAurora"));
	if (Ribbon.RectLightComponent != nullptr)
	{
		Ribbon.RectLightComponent.SetIntensity(12500.0);
		Ribbon.RectLightComponent.SetSourceWidth(1800.0);
		Ribbon.RectLightComponent.SetSourceHeight(450.0);
		Ribbon.RectLightComponent.SetAttenuationRadius(4800.0);
		Ribbon.RectLightComponent.SetLightColor(AuroraColors[AIdx]);
		CodeMode::Reflection::SetPropertyText(Ribbon.RectLightComponent, "bCastShadows", "False");
	}
	AuroraLightsSpawned += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "ArcticTwilightAurora");
Report.SetNumberField("auroraLightsSpawned", AuroraLightsSpawned);
Report.SetNumberField("fogActorsTuned", FogActors.Num());

UE_LOGFMT(LogAngelscript, Log, "Applied arctic twilight aurora preset with {} overhead emerald-violet ribbon lights.", AuroraLightsSpawned);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
