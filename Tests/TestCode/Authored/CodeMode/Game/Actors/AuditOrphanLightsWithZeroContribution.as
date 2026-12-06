/**
 * @version v1
 * @summary Audits level light actors for zero-intensity, tiny-radius, or hidden shadow-casting lights that waste light-grid slots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-orphan-lights-with-zero-contribution
 */
/**
 * @begin audit-orphan-lights-with-zero-contribution
 * @summary Inspects ULightComponent and ULocalLightComponent intensity, visibility, shadow casting, and attenuation radius to flag dead lights.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for dead light audit.");
}

const float32 MinUsefulRadius = 10.0f;
TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 ZeroIntensityCount = 0;
int32 TinyRadiusCount = 0;
int32 HiddenShadowCasterCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < Lights.Num(); ++Idx)
{
	ALight LightActor = Lights[Idx];
	if (LightActor == nullptr)
	{
		continue;
	}

	ULightComponent LightComp = LightActor.LightComponent;
	if (LightComp == nullptr)
	{
		continue;
	}

	FJsonArray Flags;
	if (LightComp.Intensity <= 0.0f)
	{
		ZeroIntensityCount += 1;
		Flags.AddString("zero-intensity");
	}

	if ((LightActor.IsHidden() || !LightComp.IsVisible()) && LightComp.CastShadows)
	{
		HiddenShadowCasterCount += 1;
		Flags.AddString("hidden-with-cast-shadows");
	}

	ULocalLightComponent LocalLight = Cast<ULocalLightComponent>(LightComp);
	float32 Radius = -1.0f;
	if (LocalLight != nullptr)
	{
		Radius = LocalLight.AttenuationRadius;
		if (Radius < MinUsefulRadius)
		{
			TinyRadiusCount += 1;
			Flags.AddString("tiny-attenuation-radius");
		}
	}

	if (Flags.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
		Item.SetStringField("lightClass", f"{LightComp.GetClass().GetName()}");
		Item.SetNumberField("intensity", LightComp.Intensity);
		Item.SetNumberField("attenuationRadius", Radius);
		Item.SetArrayField("flags", Flags);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalLights", Lights.Num());
Report.SetNumberField("zeroIntensityLights", ZeroIntensityCount);
Report.SetNumberField("tinyRadiusLights", TinyRadiusCount);
Report.SetNumberField("hiddenShadowCasters", HiddenShadowCasterCount);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Light hygiene audit: {Lights.Num()} lights scanned, {Anomalies.Num()} zero-contribution or misconfigured lights found.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
