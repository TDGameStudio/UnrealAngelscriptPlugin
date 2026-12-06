/**
 * @version v1
 * @summary Detects stationary shadow-casting lights exceeding the four-overlap Lightmass red-X channel limit.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-stationary-light-overlap-red-x
 */
/**
 * @begin detect-stationary-light-overlap-red-x
 * @summary Builds an attenuation-sphere overlap graph across all Stationary shadow-casting local lights and flags any light with four or more overlapping peers.
 * @topic CodeMode
 */
TArray<ALocalLight> LocalLights;
GetAllActorsOfClass(LocalLights);

TArray<FString> LightNames;
TArray<FVector> LightPositions;
TArray<float> LightRadii;

for (int32 Index = 0; Index < LocalLights.Num(); ++Index)
{
	ALocalLight LightActor = LocalLights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	ULocalLightComponent Comp = Cast<ULocalLightComponent>(LightActor.LightComponent);
	if (Comp == nullptr || Comp.Mobility != EComponentMobility::Stationary || !Comp.CastShadows)
	{
		continue;
	}

	LightNames.Add(LightActor.GetActorNameOrLabel());
	LightPositions.Add(LightActor.GetActorLocation());
	LightRadii.Add(Comp.AttenuationRadius);
}

int32 RedXCount = 0;
int32 MaxOverlapSeen = 0;
FJsonArray RedXLights;

for (int32 FirstIdx = 0; FirstIdx < LightNames.Num(); ++FirstIdx)
{
	int32 OverlapCount = 0;
	for (int32 SecondIdx = 0; SecondIdx < LightNames.Num(); ++SecondIdx)
	{
		if (FirstIdx == SecondIdx)
		{
			continue;
		}

		float Dist = LightPositions[FirstIdx].Distance(LightPositions[SecondIdx]);
		if (Dist < (LightRadii[FirstIdx] + LightRadii[SecondIdx]))
		{
			OverlapCount += 1;
		}
	}

	if (OverlapCount > MaxOverlapSeen)
	{
		MaxOverlapSeen = OverlapCount;
	}

	if (OverlapCount >= 4)
	{
		RedXCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("light", LightNames[FirstIdx]);
		Entry.SetNumberField("overlapCount", OverlapCount);
		Entry.SetNumberField("attenuationRadius", LightRadii[FirstIdx]);
		RedXLights.AddObject(Entry);
	}
}

if (RedXCount > 0)
{
	Warning(f"Stationary light overlap audit flagged {RedXCount} red-X lights (max overlap {MaxOverlapSeen}).");
}
else
{
	Log(f"All {LightNames.Num()} stationary shadow-casting lights stay within the 4-channel overlap limit (max {MaxOverlapSeen}).");
}

FJsonObject Report;
Report.SetNumberField("stationaryShadowLightCount", LightNames.Num());
Report.SetNumberField("redXLightCount", RedXCount);
Report.SetNumberField("maxOverlapSeen", MaxOverlapSeen);
Report.SetArrayField("redXLights", RedXLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
