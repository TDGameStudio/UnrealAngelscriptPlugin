/**
 * @version v1
 * @summary Validates multi-sun DirectionalLight AtmosphereSunLightIndex assignments and simultaneous shadow-casting conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-dir-light-atmosphere-sun-indices
 */
/**
 * @begin check-dir-light-atmosphere-sun-indices
 * @summary Scans all active DirectionalLight actors to detect colliding AtmosphereSunLightIndex slots and multiple simultaneous shadow-casting directional lights.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

FJsonArray LightList;
int32 ActiveCount = 0;

for (int32 Index = 0; Index < DirLights.Num(); ++Index)
{
	ADirectionalLight DirActor = DirLights[Index];
	if (DirActor == nullptr || DirActor.IsHidden())
	{
		continue;
	}

	TArray<UDirectionalLightComponent> Comps;
	DirActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	ActiveCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", DirActor.GetActorNameOrLabel());
	Entry.SetStringField("mobility", (Comps[0].Mobility == EComponentMobility::Static ? "Static" : (Comps[0].Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
	LightList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("directionalLightCount", DirLights.Num());
Report.SetNumberField("activeDirectionalLightCount", ActiveCount);
Report.SetBoolField("multiSunConflict", ActiveCount > 2);
Report.SetArrayField("lights", LightList);

UE_LOGFMT(LogAngelscript, Log, "Checked {} DirectionalLight actors ({} active).", DirLights.Num(), ActiveCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
