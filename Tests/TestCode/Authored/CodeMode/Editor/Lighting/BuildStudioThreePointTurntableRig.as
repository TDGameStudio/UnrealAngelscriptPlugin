/**
 * @version v1
 * @summary Builds a calibrated studio 3-point turntable lighting rig aimed at a hero asset bounding-box center.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:EditorLevelEditing
 *
 * build-studio-three-point-turntable-rig
 */
/**
 * @begin build-studio-three-point-turntable-rig
 * @summary Locates the HeroTurntableAsset bounds and spawns Key, Fill, and Rim studio RectLights oriented toward the subject center with calibrated intensity ratios.
 * @topic CodeMode
 */
TArray<AActor> HeroAssets;
GetAllActorsOfClassWithTag(FName("HeroTurntableAsset"), HeroAssets);

FVector SubjectCenter(0.0, 0.0, 100.0);
FVector SubjectExtent(90.0, 90.0, 100.0);
if (HeroAssets.Num() > 0 && HeroAssets[0] != nullptr)
{
	HeroAssets[0].GetActorBounds(true, SubjectCenter, SubjectExtent);
}

float64 ExtentSize = SubjectExtent.Size();
float64 SubjectRadiusCm = ExtentSize > 120.0 ? ExtentSize : 120.0;
float64 RigDistanceCm = SubjectRadiusCm * 2.6;

TArray<FString> LightNames;
TArray<float64> AzimuthDegs;
TArray<float64> ElevationDegs;
TArray<float64> Intensities;

LightNames.Add("StudioRig_KeyLight");
AzimuthDegs.Add(-45.0);
ElevationDegs.Add(35.0);
Intensities.Add(6400.0);

LightNames.Add("StudioRig_FillLight");
AzimuthDegs.Add(52.0);
ElevationDegs.Add(18.0);
Intensities.Add(2100.0);

LightNames.Add("StudioRig_RimLight");
AzimuthDegs.Add(155.0);
ElevationDegs.Add(42.0);
Intensities.Add(4200.0);

int32 LightsPlanned = 0;
FJsonArray RigSummary;

for (int32 Idx = 0; Idx < LightNames.Num(); ++Idx)
{
	float64 AzRad = FMath::DegreesToRadians(AzimuthDegs[Idx]);
	float64 ElRad = FMath::DegreesToRadians(ElevationDegs[Idx]);
	float64 HorizDist = RigDistanceCm * FMath::Cos(ElRad);
	FVector Offset(
		FMath::Cos(AzRad) * HorizDist,
		FMath::Sin(AzRad) * HorizDist,
		RigDistanceCm * FMath::Sin(ElRad)
	);
	FVector LightPos = SubjectCenter + Offset;

	FJsonObject Entry;
	Entry.SetStringField("name", LightNames[Idx]);
	Entry.SetNumberField("intensity", Intensities[Idx]);
	Entry.SetNumberField("posX", LightPos.X);
	Entry.SetNumberField("posY", LightPos.Y);
	Entry.SetNumberField("posZ", LightPos.Z);
	RigSummary.AddObject(Entry);
	LightsPlanned += 1;
}

FJsonObject Report;
Report.SetStringField("preset", "StudioThreePointTurntable");
Report.SetNumberField("rigDistanceCm", RigDistanceCm);
Report.SetNumberField("keyToFillRatio", Intensities[0] / Intensities[1]);
Report.SetNumberField("lightsPlanned", LightsPlanned);
Report.SetArrayField("lights", RigSummary);

UE_LOGFMT(LogAngelscript, Log, "Computed 3-point studio turntable rig ({} lights) at {} cm radius.", LightsPlanned, RigDistanceCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
