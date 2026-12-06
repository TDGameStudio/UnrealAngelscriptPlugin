/**
 * @version v1
 * @summary Deep-audits ExponentialHeightFog volumetric scattering, extinction scale, view distance, and second-layer density conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-exponential-height-fog-volumetric-and-second-layer
 */
/**
 * @begin audit-exponential-height-fog-volumetric-and-second-layer
 * @summary Inspects UExponentialHeightFogComponent volumetric fog parameters and SecondFogData to catch excessive GPU froxel ranges or conflicting fog layers.
 * @topic CodeMode
 */
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);

int32 VolumetricEnabledCount = 0;
int32 FlaggedFogCount = 0;
FJsonArray FogEntries;

for (int32 Index = 0; Index < FogActors.Num(); ++Index)
{
	AExponentialHeightFog FogActor = FogActors[Index];
	if (FogActor == nullptr || FogActor.Component == nullptr)
	{
		continue;
	}

	UExponentialHeightFogComponent Comp = FogActor.Component;
	bool bVolumetric = Comp.bEnableVolumetricFog;
	if (bVolumetric)
	{
		VolumetricEnabledCount += 1;
	}

	float FogDensity = Comp.FogDensity;
	float SecondDensity = Comp.SecondFogData.FogDensity;
	float VolumetricDist = Comp.VolumetricFogDistance;
	float ExtinctionScale = Comp.VolumetricFogExtinctionScale;
	float ScatteringDist = Comp.VolumetricFogScatteringDistribution;
	float StartDist = Comp.StartDistance;

	FJsonArray Issues;
	if (bVolumetric && VolumetricDist > 12000.0f)
	{
		Issues.AddString(f"VolumetricFogDistance ({VolumetricDist} cm) degrades froxel depth precision near the camera.");
	}
	if (bVolumetric && ExtinctionScale > 4.0f)
	{
		Issues.AddString(f"VolumetricFogExtinctionScale ({ExtinctionScale}) risks heavy indoor light attenuation.");
	}
	if (bVolumetric && (ScatteringDist < -0.9f || ScatteringDist > 0.9f))
	{
		Issues.AddString(f"VolumetricFogScatteringDistribution ({ScatteringDist}) creates extreme forward/back scatter spikes.");
	}
	if (FogDensity > 0.1f && SecondDensity > 0.1f)
	{
		Issues.AddString("Both primary and secondary fog layers have high density (>0.1), causing opaque near-clipping.");
	}
	if (StartDist > 0.0f && bVolumetric && StartDist > VolumetricDist)
	{
		Issues.AddString("Fog StartDistance exceeds VolumetricFogDistance, leaving a visual gap.");
	}

	if (Issues.Num() > 0)
	{
		FlaggedFogCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", FogActor.GetActorNameOrLabel());
	Entry.SetBoolField("volumetricFogEnabled", bVolumetric);
	Entry.SetNumberField("primaryDensity", FogDensity);
	Entry.SetNumberField("secondLayerDensity", SecondDensity);
	Entry.SetNumberField("volumetricFogDistance", VolumetricDist);
	Entry.SetNumberField("extinctionScale", ExtinctionScale);
	Entry.SetArrayField("issues", Issues);
	FogEntries.AddObject(Entry);
}

Log(f"Audited {FogActors.Num()} ExponentialHeightFog actors ({VolumetricEnabledCount} volumetric, {FlaggedFogCount} flagged).");

FJsonObject Report;
Report.SetNumberField("fogActorCount", FogActors.Num());
Report.SetNumberField("volumetricEnabledCount", VolumetricEnabledCount);
Report.SetNumberField("flaggedFogCount", FlaggedFogCount);
Report.SetArrayField("fogActors", FogEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
