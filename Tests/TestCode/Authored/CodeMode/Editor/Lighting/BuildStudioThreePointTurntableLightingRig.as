/**
 * @version v1
 * @summary Builds a calibrated studio 3-point turntable lighting rig aimed at a hero asset bounding-box center.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * build-studio-three-point-turntable-lighting-rig
 */
/**
 * @begin build-studio-three-point-turntable-lighting-rig
 * @summary Locates the HeroTurntableAsset bounds and spawns Key, Fill, and Rim studio RectLights oriented toward the subject center with calibrated intensity ratios.
 * @topic CodeMode
 */
TArray<AActor> HeroAssets;
GetAllActorsOfClassWithTag(n"HeroTurntableAsset", HeroAssets);

FVector SubjectCenter(0.0, 0.0, 100.0);
FVector SubjectExtent(90.0, 90.0, 100.0);
if (HeroAssets.Num() > 0 && HeroAssets[0] != nullptr)
{
	HeroAssets[0].GetActorBounds(true, SubjectCenter, SubjectExtent);
}

float64 SubjectRadiusCm = Math::Max(120.0, SubjectExtent.Size());
float64 RigDistanceCm = SubjectRadiusCm * 2.6;

// Parallel arrays defining Key, Fill, and Rim studio light parameters
TArray<FString> LightNames;
TArray<float64> AzimuthDegs;
TArray<float64> ElevationDegs;
TArray<float64> Intensities;
TArray<FLinearColor> Colors;
TArray<float64> SourceWidths;

// Warm softbox Key light (45 deg front-right, 35 deg elevation)
LightNames.Add("StudioRig_KeyLight");
AzimuthDegs.Add(-45.0);
ElevationDegs.Add(35.0);
Intensities.Add(6400.0);
Colors.Add(FLinearColor(1.0, 0.94, 0.86, 1.0));
SourceWidths.Add(180.0);

// Cool diffused Fill light (opposite front-left, 18 deg elevation, 1:3 ratio)
LightNames.Add("StudioRig_FillLight");
AzimuthDegs.Add(52.0);
ElevationDegs.Add(18.0);
Intensities.Add(2100.0);
Colors.Add(FLinearColor(0.82, 0.91, 1.0, 1.0));
SourceWidths.Add(260.0);

// Crisp high Rim / Backlight separating silhouette from studio backdrop
LightNames.Add("StudioRig_RimLight");
AzimuthDegs.Add(155.0);
ElevationDegs.Add(42.0);
Intensities.Add(4200.0);
Colors.Add(FLinearColor(0.92, 0.96, 1.0, 1.0));
SourceWidths.Add(120.0);

int32 LightsSpawned = 0;
FJsonArray RigSummary;

for (int32 Idx = 0; Idx < LightNames.Num(); ++Idx)
{
	float64 AzRad = Math::DegreesToRadians(AzimuthDegs[Idx]);
	float64 ElRad = Math::DegreesToRadians(ElevationDegs[Idx]);

	float64 HorizDist = RigDistanceCm * Math::Cos(ElRad);
	FVector Offset(
		Math::Cos(AzRad) * HorizDist,
		Math::Sin(AzRad) * HorizDist,
		RigDistanceCm * Math::Sin(ElRad)
	);
	FVector LightPos = SubjectCenter + Offset;

	// Aim RectLight directly at SubjectCenter
	FVector AimDir = (SubjectCenter - LightPos).GetSafeNormal();
	float64 AimYaw = Math::RadiansToDegrees(Math::Atan2(AimDir.Y, AimDir.X));
	float64 AimPitch = Math::RadiansToDegrees(Math::Asin(Math::Clamp(AimDir.Z, -1.0, 1.0)));
	FRotator AimRot(AimPitch, AimYaw, 0.0);

	ARectLight StudioLight = Cast<ARectLight>(Actor::SpawnActor(ARectLight::StaticClass(), LightPos, AimRot));
	if (StudioLight == nullptr)
	{
		continue;
	}

	StudioLight.Modify();
	StudioLight.SetActorLabel(LightNames[Idx]);
	StudioLight.Tags.Add(n"MoodLightingRig");
	StudioLight.Tags.Add(n"StudioThreePoint");

	if (StudioLight.RectLightComponent != nullptr)
	{
		StudioLight.RectLightComponent.SetIntensity(Intensities[Idx]);
		StudioLight.RectLightComponent.SetSourceWidth(SourceWidths[Idx]);
		StudioLight.RectLightComponent.SetSourceHeight(SourceWidths[Idx] * 0.75);
		StudioLight.RectLightComponent.SetAttenuationRadius(RigDistanceCm * 2.5);
		StudioLight.RectLightComponent.SetLightColor(Colors[Idx]);
	}

	FJsonObject Entry;
	Entry.SetStringField("name", LightNames[Idx]);
	Entry.SetNumberField("intensity", Intensities[Idx]);
	Entry.SetNumberField("azimuthDeg", AzimuthDegs[Idx]);
	Entry.SetNumberField("elevationDeg", ElevationDegs[Idx]);
	RigSummary.AddObject(Entry);
	LightsSpawned += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "StudioThreePointTurntable");
Report.SetNumberField("rigDistanceCm", RigDistanceCm);
Report.SetNumberField("keyToFillRatio", Intensities[0] / Intensities[1]);
Report.SetNumberField("lightsSpawned", LightsSpawned);
Report.SetArrayField("lights", RigSummary);

Log(f"Spawned 3-point studio turntable rig ({LightsSpawned} RectLights) at {RigDistanceCm} cm radius around hero subject.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
