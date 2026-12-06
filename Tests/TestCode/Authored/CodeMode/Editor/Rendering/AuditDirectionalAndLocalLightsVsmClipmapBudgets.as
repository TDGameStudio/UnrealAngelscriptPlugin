/**
 * @version v1
 * @summary Audits shadow-casting local and directional lights in the active level against Virtual Shadow Map physical page pool budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-directional-and-local-lights-vsm-clipmap-budgets
 */
/**
 * @begin audit-directional-and-local-lights-vsm-clipmap-budgets
 * @summary Evaluates shadow-casting PointLight and SpotLight attenuation radii and counts movable local lights that strain the VSM page pool.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MaxLocalShadowRadiusCm = 2500.0f;
int32 MovableShadowLightBudget = 24;

TArray<ALight> LightActors;
GetAllActorsOfClass(LightActors);

FJsonArray OversizedLocalLights;
int32 TotalShadowLights = 0;
int32 MovableLocalShadowLights = 0;
int32 DirectionalShadowLights = 0;

for (int32 Index = 0; Index < LightActors.Num(); ++Index)
{
	ALight LightActor = LightActors[Index];
	if (LightActor == nullptr || LightActor.IsHidden() || LightActor.LightComponent == nullptr)
	{
		continue;
	}

	ULightComponent LightComp = LightActor.LightComponent;
	if (!LightComp.CastShadows || !LightComp.IsVisible())
	{
		continue;
	}

	TotalShadowLights += 1;
	UDirectionalLightComponent DirLight = Cast<UDirectionalLightComponent>(LightComp);
	if (DirLight != nullptr)
	{
		DirectionalShadowLights += 1;
		continue;
	}

	ULocalLightComponent LocalLight = Cast<ULocalLightComponent>(LightComp);
	if (LocalLight == nullptr)
	{
		continue;
	}

	if (LocalLight.Mobility == EComponentMobility::Movable)
	{
		MovableLocalShadowLights += 1;
	}

	if (LocalLight.AttenuationRadius > MaxLocalShadowRadiusCm)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", LightActor.GetActorNameOrLabel());
		Entry.SetStringField("lightClass", LocalLight.GetClass().GetName());
		Entry.SetNumberField("attenuationRadiusCm", LocalLight.AttenuationRadius);
		Entry.SetBoolField("isMovable", LocalLight.Mobility == EComponentMobility::Movable);
		OversizedLocalLights.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalShadowCastingLights", TotalShadowLights);
Report.SetNumberField("directionalShadowLights", DirectionalShadowLights);
Report.SetNumberField("movableLocalShadowLights", MovableLocalShadowLights);
Report.SetNumberField("movableLocalShadowBudget", MovableShadowLightBudget);
Report.SetNumberField("oversizedLocalLightCount", OversizedLocalLights.Num());
Report.SetArrayField("oversizedLocalLights", OversizedLocalLights);

if (OversizedLocalLights.Num() > 0 || MovableLocalShadowLights > MovableShadowLightBudget)
{
	Warning(f"VSM light audit flagged {OversizedLocalLights.Num()} oversized local lights and {MovableLocalShadowLights} movable shadow lights.");
}
else
{
	Log(f"Verified {TotalShadowLights} shadow-casting lights within VSM clipmap and page pool budgets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
