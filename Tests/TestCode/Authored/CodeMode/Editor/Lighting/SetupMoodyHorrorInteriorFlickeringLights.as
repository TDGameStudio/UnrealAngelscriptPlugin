/**
 * @version v1
 * @summary Configures a moody horror interior lighting rig with sickly fluorescent pools, deep vignette PostProcess, and flicker-profile tags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:EditorLevelEditing
 *
 * setup-moody-horror-interior-flickering-lights
 */
/**
 * @begin setup-moody-horror-interior-flickering-lights
 * @summary Spawns narrow-cone greenish fluorescent ceiling spotlights over HorrorCorridorNode markers, sets dark shadow crush PostProcess, and tags lights for runtime flicker profiles.
 * @topic CodeMode
 */
TArray<AActor> CorridorNodes;
GetAllActorsOfClassWithTag(FName("HorrorCorridorNode"), CorridorNodes);

// Dim any existing SkyLight to near-zero so unlit corners drop into pitch shadow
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
		SkyComps[0].SetIntensity(0.08);
		SkyComps[0].SetLightColor(FLinearColor(0.22, 0.30, 0.34, 1.0));
	}
}

TArray<FVector> LightPositions;
if (CorridorNodes.Num() > 0)
{
	for (int32 NIdx = 0; NIdx < CorridorNodes.Num(); ++NIdx)
	{
		if (CorridorNodes[NIdx] != nullptr)
		{
			LightPositions.Add(CorridorNodes[NIdx].GetActorLocation() + FVector(0.0, 0.0, 290.0));
		}
	}
}
else
{
	for (int32 Step = 0; Step < 4; ++Step)
	{
		LightPositions.Add(FVector(float64(Step) * 580.0, 0.0, 290.0));
	}
}

int32 PracticalSpotsSpawned = 0;
int32 FlickerTaggedCount = 0;
FJsonArray FlickerManifest;

for (int32 LIdx = 0; LIdx < LightPositions.Num(); ++LIdx)
{
	ASpotLight Spot = Cast<ASpotLight>(Actor::SpawnActor(ASpotLight::StaticClass(), LightPositions[LIdx], FRotator(-90.0, 0.0, 0.0)));
	if (Spot == nullptr) continue;

	bool bIsFlickering = (LIdx % 2 == 1);
	Spot.Modify();
	Spot.SetActorLabel(bIsFlickering ? FString::Format("Horror_FlickerFluorescent_{}", LIdx) : FString::Format("Horror_SteadyFluorescent_{}", LIdx));
	Spot.Tags.Add(FName("MoodLightingRig"));
	Spot.Tags.Add(FName("HorrorInterior"));

	if (bIsFlickering)
	{
		Spot.Tags.Add(FName("FlickerProfile:BrokenBallast"));
		FlickerTaggedCount += 1;
	}

	if (Spot.SpotLightComponent != nullptr)
	{
		Spot.SpotLightComponent.SetIntensity(bIsFlickering ? 1450.0 : 1950.0);
		Spot.SpotLightComponent.SetAttenuationRadius(520.0);
		Spot.SpotLightComponent.SetInnerConeAngle(18.0);
		Spot.SpotLightComponent.SetOuterConeAngle(42.0);
		// Pale sickly green-cyan fluorescent hue
		Spot.SpotLightComponent.SetLightColor(FLinearColor(0.68, 0.94, 0.78, 1.0));
		CodeMode::Reflection::SetPropertyText(Spot.SpotLightComponent, "VolumetricScatteringIntensity", "1.8");
	}

	FJsonObject Entry;
	Entry.SetStringField("light", Spot.GetActorNameOrLabel());
	Entry.SetBoolField("flickering", bIsFlickering);
	Entry.SetStringField("profile", bIsFlickering ? "BrokenBallast" : "SteadyHum");
	FlickerManifest.AddObject(Entry);
	PracticalSpotsSpawned += 1;
}

// Configure claustrophobic vignette, film grain, and low-key exposure on PostProcessVolumes
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
for (int32 PIdx = 0; PIdx < PPVolumes.Num(); ++PIdx)
{
	APostProcessVolume PPV = PPVolumes[PIdx];
	if (PPV == nullptr) continue;
	PPV.Modify();
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_VignetteIntensity", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.VignetteIntensity", "0.78");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_FilmGrainIntensity", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.FilmGrainIntensity", "0.35");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.bOverride_AutoExposureBias", "True");
	CodeMode::Reflection::SetPropertyText(PPV, "Settings.AutoExposureBias", "-1.15");
}

FJsonObject Report;
Report.SetStringField("preset", "MoodyHorrorInterior");
Report.SetNumberField("practicalSpotsSpawned", PracticalSpotsSpawned);
Report.SetNumberField("flickerTaggedLights", FlickerTaggedCount);
Report.SetArrayField("lights", FlickerManifest);

UE_LOGFMT(LogAngelscript, Log, "Configured horror interior rig: {} narrow fluorescent spots ({} tagged BrokenBallast flicker).", PracticalSpotsSpawned, FlickerTaggedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
