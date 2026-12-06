/**
 * @version v1
 * @summary Audits runtime APostProcessVolume actors for enabled state, unbound global overrides, zero blend weight, and priority ties at the active camera position.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LightingAndVolumes
 *
 * audit-post-process-volume-blend-weight-and-priority-stack
 */
/**
 * @begin audit-post-process-volume-blend-weight-and-priority-stack
 * @summary Evaluates APostProcessVolume priority, BlendWeight, and unbound flags across the runtime world to detect ambiguous volume stacking.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for post-process volume stack audit.");
}

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 EnabledCount = 0;
int32 UnboundCount = 0;
int32 ZeroBlendWeightCount = 0;
TMap<int32, int32> PriorityCounts;
FJsonArray VolumeSummaries;

for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	APostProcessVolume Vol = Volumes[Idx];
	if (Vol == nullptr)
	{
		continue;
	}

	if (!Vol.bEnabled)
	{
		continue;
	}

	EnabledCount += 1;
	if (Vol.bUnbound)
	{
		UnboundCount += 1;
	}
	if (Vol.BlendWeight <= 0.001f)
	{
		ZeroBlendWeightCount += 1;
	}

	int32 PrioBucket = Math::RoundToInt(Vol.Priority);
	int32 Existing = 0;
	PriorityCounts.Find(PrioBucket, Existing);
	PriorityCounts.Add(PrioBucket, Existing + 1);

	FJsonObject Entry;
	Entry.SetStringField("volume", Vol.GetActorNameOrLabel());
	Entry.SetBoolField("unbound", Vol.bUnbound);
	Entry.SetNumberField("priority", Vol.Priority);
	Entry.SetNumberField("blendWeight", Vol.BlendWeight);
	Entry.SetNumberField("blendRadius", Vol.BlendRadius);
	VolumeSummaries.AddObject(Entry);
}

int32 PriorityTieBuckets = 0;
FJsonArray TiedPriorities;
for (auto Key, auto Value : PriorityCounts)
{
	if (Value > 1)
	{
		PriorityTieBuckets += 1;
		FJsonObject Tie;
		Tie.SetNumberField("priority", Key);
		Tie.SetNumberField("volumeCount", Value);
		TiedPriorities.AddObject(Tie);
	}
}

FJsonObject Report;
Report.SetNumberField("totalPostProcessVolumes", Volumes.Num());
Report.SetNumberField("enabledVolumes", EnabledCount);
Report.SetNumberField("unboundVolumes", UnboundCount);
Report.SetNumberField("zeroBlendWeightVolumes", ZeroBlendWeightCount);
Report.SetNumberField("priorityTieBuckets", PriorityTieBuckets);
Report.SetArrayField("tiedPriorities", TiedPriorities);
Report.SetArrayField("volumes", VolumeSummaries);

Log(f"PostProcess volume stack audit: {EnabledCount} enabled ({UnboundCount} unbound), {PriorityTieBuckets} priority tie buckets.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
