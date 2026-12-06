/**
 * @version v1
 * @summary Audits spot light inner and outer cone angles to catch inverted cones, razor-sharp edges, and overly wide frustums.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-spot-light-cone-angles-and-falloff
 */
/**
 * @begin audit-spot-light-cone-angles-and-falloff
 * @summary Inspects all spot light components for degenerate inner/outer cone angle ratios and extreme cone widths.
 * @topic CodeMode
 */
const float MaxRecommendedOuterAngle = 80.0;
const float MinUsefulOuterAngle = 2.0;

TArray<ASpotLight> SpotLights;
GetAllActorsOfClass(SpotLights);

int32 CheckedSpots = 0;
int32 InvertedOrFlatCount = 0;
int32 OverWideCount = 0;
int32 TooNarrowCount = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < SpotLights.Num(); ++Index)
{
	ASpotLight SpotActor = SpotLights[Index];
	if (SpotActor == nullptr || SpotActor.IsHidden())
	{
		continue;
	}

	TArray<USpotLightComponent> Comps;
	SpotActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		USpotLightComponent SpotComp = Comps[CompIdx];
		if (SpotComp == nullptr || !SpotComp.IsVisible())
		{
			continue;
		}

		CheckedSpots += 1;
		float InnerAngle = SpotComp.InnerConeAngle;
		float OuterAngle = SpotComp.OuterConeAngle;
		FString Issue = "";

		if (OuterAngle < MinUsefulOuterAngle)
		{
			TooNarrowCount += 1;
			Issue = "OuterConeTooNarrow";
		}
		else if (OuterAngle > MaxRecommendedOuterAngle)
		{
			OverWideCount += 1;
			Issue = "OuterConeTooWide";
		}
		else if (InnerAngle >= OuterAngle)
		{
			InvertedOrFlatCount += 1;
			Issue = "InnerGreaterOrEqualOuter";
		}

		if (!Issue.IsEmpty())
		{
			FJsonObject Item;
			Item.SetStringField("actor", SpotActor.GetActorNameOrLabel());
			Item.SetStringField("issue", Issue);
			Item.SetNumberField("innerConeAngle", InnerAngle);
			Item.SetNumberField("outerConeAngle", OuterAngle);
			Findings.AddObject(Item);
		}
	}
}

Log(f"Audited {CheckedSpots} spot lights: {Findings.Num()} cone angle issues found.");

FJsonObject Report;
Report.SetNumberField("checkedSpotLights", CheckedSpots);
Report.SetNumberField("invertedOrFlatCount", InvertedOrFlatCount);
Report.SetNumberField("overWideCount", OverWideCount);
Report.SetNumberField("tooNarrowCount", TooNarrowCount);
Report.SetArrayField("findings", Findings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
