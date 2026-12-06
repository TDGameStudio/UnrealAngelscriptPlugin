/**
 * @version v1
 * @summary Cross-checks runtime weather state tags against post-process volume blend weights and exponential height fog density to detect desynchronized transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LightingAndVolumes
 *
 * audit-dynamic-weather-post-process-and-fog-blend-coherence
 */
/**
 * @begin audit-dynamic-weather-post-process-and-fog-blend-coherence
 * @summary Verifies that Weather:Storm and Weather:Clear volumes and fog actors maintain coherent blend weights without stuck mid-transition states.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for weather blend coherence audit.");
}

TArray<APostProcessVolume> StormPP;
GetAllActorsOfClassWithTag(n"Weather:Storm", StormPP);

TArray<APostProcessVolume> ClearPP;
GetAllActorsOfClassWithTag(n"Weather:Clear", ClearPP);

float32 MaxStormWeight = 0.0f;
for (int32 Idx = 0; Idx < StormPP.Num(); ++Idx)
{
	if (StormPP[Idx] != nullptr && StormPP[Idx].bEnabled)
	{
		MaxStormWeight = Math::Max(MaxStormWeight, StormPP[Idx].BlendWeight);
	}
}

float32 MaxClearWeight = 0.0f;
for (int32 Idx = 0; Idx < ClearPP.Num(); ++Idx)
{
	if (ClearPP[Idx] != nullptr && ClearPP[Idx].bEnabled)
	{
		MaxClearWeight = Math::Max(MaxClearWeight, ClearPP[Idx].BlendWeight);
	}
}

TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);
float32 PeakFogDensity = 0.0f;
for (int32 Idx = 0; Idx < FogActors.Num(); ++Idx)
{
	if (FogActors[Idx] == nullptr)
	{
		continue;
	}
	UExponentialHeightFogComponent Comp = FogActors[Idx].GetComponentByClass(UExponentialHeightFogComponent::StaticClass());
	if (Comp != nullptr && Comp.IsVisible())
	{
		PeakFogDensity = Math::Max(PeakFogDensity, Comp.FogDensity);
	}
}

FJsonArray CoherenceWarnings;
if (MaxStormWeight > 0.9f && MaxClearWeight > 0.9f)
{
	CoherenceWarnings.AddString("storm-and-clear-post-process-both-at-full-weight");
}
if (MaxStormWeight > 0.8f && PeakFogDensity < 0.005f)
{
	CoherenceWarnings.AddString("full-storm-post-process-with-near-zero-height-fog");
}

FJsonObject Report;
Report.SetNumberField("stormVolumeCount", StormPP.Num());
Report.SetNumberField("clearVolumeCount", ClearPP.Num());
Report.SetNumberField("maxStormBlendWeight", MaxStormWeight);
Report.SetNumberField("maxClearBlendWeight", MaxClearWeight);
Report.SetNumberField("peakFogDensity", PeakFogDensity);
Report.SetNumberField("warningCount", CoherenceWarnings.Num());
Report.SetArrayField("warnings", CoherenceWarnings);

Log(f"Weather blend coherence audit: stormWeight={MaxStormWeight}, clearWeight={MaxClearWeight}, peakFog={PeakFogDensity}, warnings={CoherenceWarnings.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
