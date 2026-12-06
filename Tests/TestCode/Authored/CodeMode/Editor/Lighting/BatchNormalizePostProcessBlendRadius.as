/**
 * @version v1
 * @summary Clamps abrupt or overly wide BlendRadius values on bounded PostProcessVolumes with undoable editor transactions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * batch-normalize-post-process-blend-radius
 */
/**
 * @begin batch-normalize-post-process-blend-radius
 * @summary Calls Modify() on bounded PostProcessVolumes outside [50, 2000] cm blend radius and normalizes them for smooth camera transitions.
 * @topic CodeMode
 */
const float MinBlendRadius = 50.0;
const float MaxBlendRadius = 2000.0;

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 BoundedCount = 0;
int32 NormalizedCount = 0;
FJsonArray Updates;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr || !Vol.bEnabled || Vol.bUnbound)
	{
		continue;
	}

	BoundedCount += 1;
	float OldRadius = Vol.BlendRadius;
	float NewRadius = Math::Clamp(OldRadius, MinBlendRadius, MaxBlendRadius);
	if (Math::Abs(NewRadius - OldRadius) < 0.1)
	{
		continue;
	}

	Vol.Modify();
	Vol.BlendRadius = NewRadius;
	NormalizedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetNumberField("oldBlendRadius", OldRadius);
	Entry.SetNumberField("newBlendRadius", NewRadius);
	Updates.AddObject(Entry);
}

Log(f"Normalized BlendRadius on {NormalizedCount} of {BoundedCount} bounded PostProcessVolumes.");

FJsonObject Report;
Report.SetNumberField("boundedVolumeCount", BoundedCount);
Report.SetNumberField("normalizedCount", NormalizedCount);
Report.SetNumberField("minBlendRadius", MinBlendRadius);
Report.SetNumberField("maxBlendRadius", MaxBlendRadius);
Report.SetArrayField("updates", Updates);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
