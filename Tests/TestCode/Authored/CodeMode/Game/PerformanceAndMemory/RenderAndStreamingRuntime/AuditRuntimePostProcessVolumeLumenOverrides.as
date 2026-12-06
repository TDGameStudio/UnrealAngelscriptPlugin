/**
 * @version v1
 * @summary Audit runtime PostProcessVolume actors for expensive or conflicting Lumen GI and Reflection quality overrides.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-runtime-post-process-volume-lumen-overrides
 */
/**
 * @begin audit-runtime-post-process-volume-lumen-overrides
 * @summary Scans active APostProcessVolume actors to detect unbound or high-cost Lumen scene lighting and reflection quality multipliers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PostProcessVolume Lumen override audit.");
}

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 EnabledCount = 0;
int32 UnboundCount = 0;
int32 ExpensiveOverrideCount = 0;
FJsonArray FlaggedVolumes;

for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	APostProcessVolume Vol = Volumes[Idx];
	if (Vol == nullptr || !Vol.bEnabled)
	{
		continue;
	}

	EnabledCount += 1;
	if (Vol.bUnbound)
	{
		UnboundCount += 1;
	}

	FPostProcessSettings Settings = Vol.Settings;
	bool bHighLightingQuality = Settings.bOverride_LumenSceneLightingQuality && Settings.LumenSceneLightingQuality > 1.25f;
	bool bHighFinalGather = Settings.bOverride_LumenFinalGatherQuality && Settings.LumenFinalGatherQuality > 1.25f;
	bool bHighReflectionQuality = Settings.bOverride_LumenReflectionQuality && Settings.LumenReflectionQuality > 1.25f;

	if (bHighLightingQuality || bHighFinalGather || bHighReflectionQuality)
	{
		ExpensiveOverrideCount += 1;
		FJsonObject Item;
		Item.SetStringField("volumeName", Vol.GetActorNameOrLabel());
		Item.SetBoolField("isUnbound", Vol.bUnbound);
		Item.SetNumberField("priority", Vol.Priority);
		Item.SetNumberField("lumenSceneLightingQuality", Settings.LumenSceneLightingQuality);
		Item.SetNumberField("lumenFinalGatherQuality", Settings.LumenFinalGatherQuality);
		Item.SetNumberField("lumenReflectionQuality", Settings.LumenReflectionQuality);
		FlaggedVolumes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalPostProcessVolumes", Volumes.Num());
Report.SetNumberField("enabledVolumes", EnabledCount);
Report.SetNumberField("unboundVolumes", UnboundCount);
Report.SetNumberField("expensiveLumenOverrideVolumes", ExpensiveOverrideCount);
Report.SetBoolField("multipleUnboundConflict", UnboundCount > 1);
Report.SetArrayField("flaggedVolumes", FlaggedVolumes);

Log(f"PostProcessVolume Lumen audit: {EnabledCount} enabled ({UnboundCount} unbound), {ExpensiveOverrideCount} with quality overrides > 1.25.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
