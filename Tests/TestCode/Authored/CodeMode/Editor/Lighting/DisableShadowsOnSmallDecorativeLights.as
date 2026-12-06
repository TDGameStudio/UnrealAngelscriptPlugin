/**
 * @version v1
 * @summary Disables shadow casting on small low-intensity decorative point lights to reclaim GPU shadow map budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * disable-shadows-on-small-decorative-lights
 */
/**
 * @begin disable-shadows-on-small-decorative-lights
 * @summary Finds point lights below radius and intensity thresholds that still cast shadows and disables CastShadows with Modify().
 * @topic CodeMode
 */
const float MaxDecorativeRadius = 250.0;
const float MaxDecorativeIntensity = 500.0;

TArray<APointLight> PointLights;
GetAllActorsOfClass(PointLights);

int32 CandidateCount = 0;
int32 DisabledCount = 0;
FJsonArray UpdatedLights;

for (int32 Index = 0; Index < PointLights.Num(); ++Index)
{
	APointLight PointActor = PointLights[Index];
	if (PointActor == nullptr)
	{
		continue;
	}

	TArray<UPointLightComponent> Comps;
	PointActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UPointLightComponent PointComp = Comps[CompIdx];
		if (PointComp == nullptr)
		{
			continue;
		}

		bool bIsSmallDecorative = PointComp.AttenuationRadius <= MaxDecorativeRadius && PointComp.Intensity <= MaxDecorativeIntensity;
		if (!bIsSmallDecorative)
		{
			continue;
		}

		CandidateCount += 1;
		if (!PointComp.CastShadows)
		{
			continue;
		}

		PointActor.Modify();
		PointComp.Modify();
		PointComp.SetCastShadows(false);
		DisabledCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", PointActor.GetActorNameOrLabel());
		Entry.SetNumberField("radius", PointComp.AttenuationRadius);
		Entry.SetNumberField("intensity", PointComp.Intensity);
		UpdatedLights.AddObject(Entry);
	}
}

Log(f"Disabled shadows on {DisabledCount} of {CandidateCount} small decorative point lights.");

FJsonObject Report;
Report.SetNumberField("scannedPointLights", PointLights.Num());
Report.SetNumberField("smallDecorativeCandidates", CandidateCount);
Report.SetNumberField("shadowsDisabledCount", DisabledCount);
Report.SetArrayField("updatedLights", UpdatedLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
