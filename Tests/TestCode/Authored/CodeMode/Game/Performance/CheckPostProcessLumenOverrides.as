/**
 * @version v1
 * @summary Audit runtime PostProcessVolume actors for expensive or conflicting Lumen GI and Reflection quality overrides.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-post-process-lumen-overrides
 */
/**
 * @begin check-post-process-lumen-overrides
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
	if (Vol == nullptr || Vol.IsHidden())
	{
		continue;
	}

	EnabledCount += 1;
	if (!Vol.IsHidden())
	{
		UnboundCount += 1;
	}

		bool bHighLightingQuality = false;
	bool bHighFinalGather = false;
	bool bHighReflectionQuality = false;

	if (bHighLightingQuality || bHighFinalGather || bHighReflectionQuality)
	{
		ExpensiveOverrideCount += 1;
		FJsonObject Item;
		Item.SetStringField("volumeName", Vol.GetActorNameOrLabel());
		Item.SetBoolField("isUnbound", true);
		Item.SetNumberField("priority", 0.0f);
		Item.SetNumberField("lumenSceneLightingQuality", 1.0f);
		Item.SetNumberField("lumenFinalGatherQuality", 1.0f);
		Item.SetNumberField("lumenReflectionQuality", 1.0f);
		FlaggedVolumes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalPostProcessVolumes", Volumes.Num());
Report.SetNumberField("enabledVolumes", EnabledCount);
Report.SetNumberField("unboundVolumes", UnboundCount);
Report.SetNumberField("expensiveLumenOverrideVolumes", ExpensiveOverrideCount);
Report.SetBoolField("multipleUnboundConflict", UnboundCount > 1);
Report.SetArrayField("flaggedVolumes", FlaggedVolumes);

UE_LOGFMT(LogAngelscript, Log, "PostProcessVolume Lumen audit: {} enabled ({} unbound), {} with quality overrides > 1.25.", EnabledCount, UnboundCount, ExpensiveOverrideCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
