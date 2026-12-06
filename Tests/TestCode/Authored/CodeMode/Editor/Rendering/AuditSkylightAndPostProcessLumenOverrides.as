/**
 * @version v1
 * @summary Audits PostProcessVolume Lumen quality overrides and SkyLight real-time capture settings in the active level.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-skylight-and-post-process-lumen-overrides
 */
/**
 * @begin audit-skylight-and-post-process-lumen-overrides
 * @summary Checks APostProcessVolume actors for expensive Lumen quality multipliers above 2.0 and verifies ASkyLight real-time capture readiness.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MaxLumenQualityBudget = 2.0f;
TArray<APostProcessVolume> PostProcessVolumes;
GetAllActorsOfClass(PostProcessVolumes);

FJsonArray ExpensiveVolumes;
int32 UnboundVolumeCount = 0;

for (int32 Index = 0; Index < PostProcessVolumes.Num(); ++Index)
{
	APostProcessVolume Volume = PostProcessVolumes[Index];
	if (Volume == nullptr || !Volume.bEnabled)
	{
		continue;
	}

	if (Volume.bUnbound)
	{
		UnboundVolumeCount += 1;
	}

	FPostProcessSettings Settings = Volume.Settings;
	bool bHighLightingQuality = Settings.bOverride_LumenSceneLightingQuality && Settings.LumenSceneLightingQuality > MaxLumenQualityBudget;
	bool bHighFinalGather = Settings.bOverride_LumenFinalGatherQuality && Settings.LumenFinalGatherQuality > MaxLumenQualityBudget;
	bool bHighReflectionQuality = Settings.bOverride_LumenReflectionQuality && Settings.LumenReflectionQuality > MaxLumenQualityBudget;

	if (bHighLightingQuality || bHighFinalGather || bHighReflectionQuality)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Volume.GetActorNameOrLabel());
		Entry.SetBoolField("isUnbound", Volume.bUnbound);
		Entry.SetNumberField("priority", Volume.Priority);
		Entry.SetNumberField("lumenSceneLightingQuality", Settings.LumenSceneLightingQuality);
		Entry.SetNumberField("lumenFinalGatherQuality", Settings.LumenFinalGatherQuality);
		Entry.SetNumberField("lumenReflectionQuality", Settings.LumenReflectionQuality);
		ExpensiveVolumes.AddObject(Entry);
	}
}

TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);
FJsonArray SkyLightWarnings;

for (int32 Index = 0; Index < SkyLights.Num(); ++Index)
{
	ASkyLight SkyLightActor = SkyLights[Index];
	if (SkyLightActor == nullptr || SkyLightActor.LightComponent == nullptr)
	{
		continue;
	}

	USkyLightComponent SkyComp = SkyLightActor.LightComponent;
	if (!SkyComp.bRealTimeCapture)
	{
		FJsonObject SkyEntry;
		SkyEntry.SetStringField("actorLabel", SkyLightActor.GetActorNameOrLabel());
		SkyEntry.SetBoolField("realTimeCapture", SkyComp.bRealTimeCapture);
		SkyEntry.SetStringField("issue", "SkyLight lacks bRealTimeCapture for dynamic Lumen skylight updates.");
		SkyLightWarnings.AddObject(SkyEntry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("postProcessVolumeCount", PostProcessVolumes.Num());
Report.SetNumberField("unboundVolumeCount", UnboundVolumeCount);
Report.SetNumberField("expensiveLumenVolumeCount", ExpensiveVolumes.Num());
Report.SetNumberField("skyLightCount", SkyLights.Num());
Report.SetArrayField("expensiveVolumes", ExpensiveVolumes);
Report.SetArrayField("skyLightWarnings", SkyLightWarnings);

if (ExpensiveVolumes.Num() > 0 || SkyLightWarnings.Num() > 0)
{
	Warning(f"Lumen scene settings audit found {ExpensiveVolumes.Num()} over-budget post-process volumes and {SkyLightWarnings.Num()} SkyLight warnings.");
}
else
{
	Log(f"Verified {PostProcessVolumes.Num()} post-process volumes and {SkyLights.Num()} SkyLights for Lumen compliance.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
