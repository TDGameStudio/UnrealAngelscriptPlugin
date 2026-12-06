/**
 * @version v1
 * @summary Converts non-hero stationary fill lights inside red-X overlap clusters to Static mobility to restore baked shadow channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * convert-excess-stationary-lights-to-static
 */
/**
 * @begin convert-excess-stationary-lights-to-static
 * @summary Identifies stationary shadow-casting lights overlapping four or more peers without a HeroLight tag and demotes them to Static mobility via Modify.
 * @topic CodeMode
 */
TArray<ALocalLight> LocalLights;
GetAllActorsOfClass(LocalLights);

TArray<ALocalLight> StationaryLights;
TArray<FVector> Positions;
TArray<float> Radii;

for (int32 Index = 0; Index < LocalLights.Num(); ++Index)
{
	ALocalLight Actor = LocalLights[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}
	ULocalLightComponent Comp = Cast<ULocalLightComponent>(Actor.LightComponent);
	if (Comp == nullptr || Comp.Mobility != EComponentMobility::Stationary || !Comp.CastShadows)
	{
		continue;
	}

	StationaryLights.Add(Actor);
	Positions.Add(Actor.GetActorLocation());
	Radii.Add(Comp.AttenuationRadius);
}

int32 ConvertedCount = 0;
int32 PreservedHeroCount = 0;
FJsonArray ConvertedNames;

for (int32 FirstIdx = 0; FirstIdx < StationaryLights.Num(); ++FirstIdx)
{
	int32 ActiveOverlaps = 0;
	for (int32 SecondIdx = 0; SecondIdx < StationaryLights.Num(); ++SecondIdx)
	{
		if (FirstIdx == SecondIdx)
		{
			continue;
		}
		ULocalLightComponent PeerComp = Cast<ULocalLightComponent>(StationaryLights[SecondIdx].LightComponent);
		if (PeerComp == nullptr || PeerComp.Mobility != EComponentMobility::Stationary)
		{
			continue;
		}
		if (Positions[FirstIdx].Distance(Positions[SecondIdx]) < (Radii[FirstIdx] + Radii[SecondIdx]))
		{
			ActiveOverlaps += 1;
		}
	}

	if (ActiveOverlaps >= 4)
	{
		ALocalLight Target = StationaryLights[FirstIdx];
		if (Target.ActorHasTag(n"HeroLight"))
		{
			PreservedHeroCount += 1;
			continue;
		}

		Target.Modify();
		Target.LightComponent.Modify();
		Target.LightComponent.SetMobility(EComponentMobility::Static);
		ConvertedCount += 1;
		ConvertedNames.AddString(Target.GetActorNameOrLabel());
	}
}

Log(f"Demoted {ConvertedCount} excess stationary lights to Static (preserved {PreservedHeroCount} HeroLight actors).");

FJsonObject Report;
Report.SetNumberField("initialStationaryCount", StationaryLights.Num());
Report.SetNumberField("convertedToStaticCount", ConvertedCount);
Report.SetNumberField("preservedHeroCount", PreservedHeroCount);
Report.SetArrayField("convertedLights", ConvertedNames);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
