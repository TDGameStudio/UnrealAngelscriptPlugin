/**
 * @version v1
 * @summary Detects unbounded PostProcessVolume actors sharing identical Priority values that cause non-deterministic blending.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-unbounded-post-process-priority-conflicts
 */
/**
 * @begin audit-unbounded-post-process-priority-conflicts
 * @summary Collects all enabled infinite-extent PostProcessVolumes and flags duplicate priority values across the world.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

TArray<APostProcessVolume> UnboundedEnabled;
TArray<float> Priorities;
FJsonArray VolumeStack;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || !Vol.bEnabled || !Vol.bUnbound)
	{
		continue;
	}

	UnboundedEnabled.Add(Vol);
	Priorities.Add(Vol.Priority);

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetNumberField("priority", Vol.Priority);
	Entry.SetNumberField("blendWeight", Vol.BlendWeight);
	VolumeStack.AddObject(Entry);
}

FJsonArray ConflictPairs;
for (int32 Left = 0; Left < UnboundedEnabled.Num(); ++Left)
{
	for (int32 Right = Left + 1; Right < UnboundedEnabled.Num(); ++Right)
	{
		if (Math::Abs(Priorities[Left] - Priorities[Right]) < 0.0001)
		{
			FJsonObject Pair;
			Pair.SetStringField("first", UnboundedEnabled[Left].GetActorNameOrLabel());
			Pair.SetStringField("second", UnboundedEnabled[Right].GetActorNameOrLabel());
			Pair.SetNumberField("sharedPriority", Priorities[Left]);
			ConflictPairs.AddObject(Pair);
		}
	}
}

if (ConflictPairs.Num() > 0)
{
	Warning(f"Found {ConflictPairs.Num()} unbounded PostProcessVolume priority conflicts across {UnboundedEnabled.Num()} active unbounded volumes.");
}
else
{
	Log(f"Checked {UnboundedEnabled.Num()} enabled unbounded PostProcessVolumes; no duplicate priorities found.");
}

FJsonObject Report;
Report.SetNumberField("totalPostProcessVolumes", Volumes.Num());
Report.SetNumberField("enabledUnboundedCount", UnboundedEnabled.Num());
Report.SetNumberField("conflictPairCount", ConflictPairs.Num());
Report.SetArrayField("unboundedVolumes", VolumeStack);
Report.SetArrayField("conflicts", ConflictPairs);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
