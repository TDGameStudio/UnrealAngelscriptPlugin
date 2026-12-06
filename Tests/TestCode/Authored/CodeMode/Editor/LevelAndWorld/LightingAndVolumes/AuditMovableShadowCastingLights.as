/**
 * @version v1
 * @summary Audits all movable shadow-casting light components in the current world against a level shadow budget.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-movable-shadow-casting-lights
 */
/**
 * @begin audit-movable-shadow-casting-lights
 * @summary Counts movable shadow-casting light components by subtype and flags levels exceeding the shadow budget.
 * @topic CodeMode
 */
const int32 MaxMovableShadowLights = 16;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 TotalLights = 0;
int32 MovableShadowCount = 0;
int32 PointShadowCount = 0;
int32 SpotShadowCount = 0;
int32 RectShadowCount = 0;
int32 DirectionalShadowCount = 0;

FJsonArray Offenders;
for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> LightComps;
	LightActor.GetComponentsByClass(LightComps);
	for (int32 CompIndex = 0; CompIndex < LightComps.Num(); ++CompIndex)
	{
		ULightComponent LightComp = LightComps[CompIndex];
		if (LightComp == nullptr || !LightComp.IsVisible())
		{
			continue;
		}

		TotalLights += 1;
		if (LightComp.Mobility != EComponentMobility::Movable || !LightComp.CastShadows)
		{
			continue;
		}

		MovableShadowCount += 1;
		FString Kind = "Other";
		if (Cast<UPointLightComponent>(LightComp) != nullptr)
		{
			PointShadowCount += 1;
			Kind = "Point";
		}
		else if (Cast<USpotLightComponent>(LightComp) != nullptr)
		{
			SpotShadowCount += 1;
			Kind = "Spot";
		}
		else if (Cast<URectLightComponent>(LightComp) != nullptr)
		{
			RectShadowCount += 1;
			Kind = "Rect";
		}
		else if (Cast<UDirectionalLightComponent>(LightComp) != nullptr)
		{
			DirectionalShadowCount += 1;
			Kind = "Directional";
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", LightActor.GetActorNameOrLabel());
		Entry.SetStringField("kind", Kind);
		Entry.SetNumberField("intensity", LightComp.Intensity);
		Offenders.AddObject(Entry);
	}
}

bool bOverBudget = MovableShadowCount > MaxMovableShadowLights;
if (bOverBudget)
{
	Warning(f"Movable shadow-casting lights ({MovableShadowCount}) exceed budget ({MaxMovableShadowLights}).");
}
else
{
	Log(f"Movable shadow-casting lights ({MovableShadowCount}/{MaxMovableShadowLights}) are within budget.");
}

FJsonObject Report;
Report.SetNumberField("totalVisibleLightComponents", TotalLights);
Report.SetNumberField("movableShadowCount", MovableShadowCount);
Report.SetNumberField("budgetLimit", MaxMovableShadowLights);
Report.SetBoolField("overBudget", bOverBudget);
Report.SetNumberField("pointCount", PointShadowCount);
Report.SetNumberField("spotCount", SpotShadowCount);
Report.SetNumberField("rectCount", RectShadowCount);
Report.SetNumberField("directionalCount", DirectionalShadowCount);
Report.SetArrayField("movableShadowLights", Offenders);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
