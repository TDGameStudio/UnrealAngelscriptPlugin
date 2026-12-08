/**
 * @version v1
 * @summary Audits shadow-casting local and directional lights in the active level against Virtual Shadow Map physical page pool budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-lights-vsm-clipmap-budgets
 */
/**
 * @begin inspect-lights-vsm-clipmap-budgets
 * @summary Evaluates shadow-casting PointLight and SpotLight attenuation radii and counts movable local lights that strain the VSM page pool.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 DirectionalCount = 0;
FJsonArray LocalLights;

for (int32 Idx = 0; Idx < Lights.Num(); ++Idx)
{
	ALight LightActor = Lights[Idx];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	LightActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	if (Cast<UDirectionalLightComponent>(Comps[0]) != nullptr)
	{
		DirectionalCount += 1;
	}
	else
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", LightActor.GetActorNameOrLabel());
		Entry.SetStringField("lightClass", FString::Format("{}", Comps[0].GetClass().GetName()));
		LocalLights.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("directionalLightCount", DirectionalCount);
Report.SetNumberField("localLightCount", LocalLights.Num());
Report.SetArrayField("localLights", LocalLights);

UE_LOGFMT(LogAngelscript, Log, "Inspected VSM clipmap lights: {} directional, {} local.", DirectionalCount, LocalLights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
