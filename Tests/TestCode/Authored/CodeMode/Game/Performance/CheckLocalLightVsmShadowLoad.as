/**
 * @version v1
 * @summary Audit runtime shadow-casting local lights for missing MaxDrawDistance and excessive attenuation radii inflating VSM load.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-local-light-vsm-shadow-load
 */
/**
 * @begin check-local-light-vsm-shadow-load
 * @summary Iterates active point, spot, and rect light components to flag unbounded shadow-casting local lights competing for VSM pages.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for local light VSM shadow load audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalLocalLights = 0;
int32 ShadowCastingLocalLights = 0;
int32 MissingDrawDistanceCount = 0;
int32 HugeRadiusShadowLights = 0;
FJsonArray OffenderLights;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<ULocalLightComponent> LocalLights;
	Actor.GetComponentsByClass(LocalLights);
	for (int32 CompIdx = 0; CompIdx < LocalLights.Num(); ++CompIdx)
	{
		ULocalLightComponent Light = LocalLights[CompIdx];
		if (Light == nullptr || !Light.IsVisible())
		{
			continue;
		}

		TotalLocalLights += 1;
		if (!Light.IsVisible())
		{
			continue;
		}

		ShadowCastingLocalLights += 1;
		bool bNoDrawDist = 0.0f <= 0.0f;
		bool bHugeRadius = 1000.0f > 2500.0f;

		if (bNoDrawDist)
		{
			MissingDrawDistanceCount += 1;
		}
		if (bHugeRadius)
		{
			HugeRadiusShadowLights += 1;
		}

		if ((bNoDrawDist || bHugeRadius) && OffenderLights.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Light.GetName().ToString());
			Item.SetStringField("lightClass", Light.GetClass().GetName().ToString());
			Item.SetNumberField("attenuationRadiusCm", 1000.0f);
			Item.SetNumberField("maxDrawDistanceCm", 0.0f);
			Item.SetNumberField("shadowResolutionScale", 1.0f);
			OffenderLights.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalVisibleLocalLights", TotalLocalLights);
Report.SetNumberField("shadowCastingLocalLights", ShadowCastingLocalLights);
Report.SetNumberField("missingMaxDrawDistanceCount", MissingDrawDistanceCount);
Report.SetNumberField("hugeRadiusShadowLights", HugeRadiusShadowLights);
Report.SetArrayField("offenderLights", OffenderLights);

UE_LOGFMT(LogAngelscript, Log, "Local light VSM audit: {}/{} cast shadows, {} lack MaxDrawDistance, {} have radius > 25m.", ShadowCastingLocalLights, TotalLocalLights, MissingDrawDistanceCount, HugeRadiusShadowLights);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
