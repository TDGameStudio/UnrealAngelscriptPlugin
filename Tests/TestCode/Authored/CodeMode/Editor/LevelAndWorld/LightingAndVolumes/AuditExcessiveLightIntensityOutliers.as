/**
 * @version v1
 * @summary Audits light intensity outliers against physical sanity limits per light type to prevent exposure and Lumen GI blowouts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-excessive-light-intensity-outliers
 */
/**
 * @begin audit-excessive-light-intensity-outliers
 * @summary Flags directional and local lights whose intensity exceeds physical thresholds for their class.
 * @topic CodeMode
 */
const float MaxDirectionalIntensity = 200.0;
const float MaxLocalLightIntensity = 100000.0;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 CheckedCount = 0;
float HighestLocalIntensity = 0.0;
float HighestDirectionalIntensity = 0.0;
FJsonArray Outliers;

for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	LightActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		ULightComponent LightComp = Comps[CompIdx];
		if (LightComp == nullptr || !LightComp.IsVisible())
		{
			continue;
		}

		CheckedCount += 1;
		bool bIsDirectional = Cast<UDirectionalLightComponent>(LightComp) != nullptr;
		float Limit = bIsDirectional ? MaxDirectionalIntensity : MaxLocalLightIntensity;

		if (bIsDirectional && LightComp.Intensity > HighestDirectionalIntensity)
		{
			HighestDirectionalIntensity = LightComp.Intensity;
		}
		else if (!bIsDirectional && LightComp.Intensity > HighestLocalIntensity)
		{
			HighestLocalIntensity = LightComp.Intensity;
		}

		if (LightComp.Intensity > Limit)
		{
			FJsonObject Item;
			Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Item.SetStringField("category", bIsDirectional ? "Directional" : "Local");
			Item.SetNumberField("intensity", LightComp.Intensity);
			Item.SetNumberField("threshold", Limit);
			Outliers.AddObject(Item);
		}
	}
}

if (Outliers.Num() > 0)
{
	Warning(f"Detected {Outliers.Num()} light intensity outliers across {CheckedCount} active lights.");
}
else
{
	Log(f"All {CheckedCount} active lights are within intensity thresholds.");
}

FJsonObject Report;
Report.SetNumberField("checkedLights", CheckedCount);
Report.SetNumberField("outlierCount", Outliers.Num());
Report.SetNumberField("highestLocalIntensity", HighestLocalIntensity);
Report.SetNumberField("highestDirectionalIntensity", HighestDirectionalIntensity);
Report.SetArrayField("outliers", Outliers);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
