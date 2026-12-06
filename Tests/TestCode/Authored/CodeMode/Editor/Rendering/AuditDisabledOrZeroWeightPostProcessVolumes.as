/**
 * @version v1
 * @summary Audits PostProcessVolume actors for disabled state, zero blend weight, or degenerate bounded blend radii.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-disabled-or-zero-weight-post-process-volumes
 */
/**
 * @begin audit-disabled-or-zero-weight-post-process-volumes
 * @summary Scans all PostProcessVolumes and flags inert volumes with bEnabled=false, BlendWeight<=0, or negative BlendRadius.
 * @topic CodeMode
 */
TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

int32 DisabledCount = 0;
int32 ZeroWeightCount = 0;
int32 NegativeRadiusCount = 0;
FJsonArray InertVolumes;

for (int32 Index = 0; Index < Volumes.Num(); ++Index)
{
	APostProcessVolume Vol = Volumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	bool bDisabled = !Vol.bEnabled;
	bool bZeroWeight = Vol.BlendWeight <= 0.0;
	bool bNegRadius = !Vol.bUnbound && Vol.BlendRadius < 0.0;

	if (!bDisabled && !bZeroWeight && !bNegRadius)
	{
		continue;
	}

	if (bDisabled)
	{
		DisabledCount += 1;
	}
	if (bZeroWeight)
	{
		ZeroWeightCount += 1;
	}
	if (bNegRadius)
	{
		NegativeRadiusCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetBoolField("enabled", Vol.bEnabled);
	Entry.SetBoolField("unbound", Vol.bUnbound);
	Entry.SetNumberField("blendWeight", Vol.BlendWeight);
	Entry.SetNumberField("blendRadius", Vol.BlendRadius);
	InertVolumes.AddObject(Entry);
}

Log(f"Audited {Volumes.Num()} PostProcessVolumes: disabled={DisabledCount}, zeroWeight={ZeroWeightCount}, negativeRadius={NegativeRadiusCount}.");

FJsonObject Report;
Report.SetNumberField("totalVolumes", Volumes.Num());
Report.SetNumberField("disabledCount", DisabledCount);
Report.SetNumberField("zeroWeightCount", ZeroWeightCount);
Report.SetNumberField("negativeRadiusCount", NegativeRadiusCount);
Report.SetArrayField("inertVolumes", InertVolumes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
