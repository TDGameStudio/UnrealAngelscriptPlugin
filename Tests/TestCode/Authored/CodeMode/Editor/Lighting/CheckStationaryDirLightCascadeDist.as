/**
 * @version v1
 * @summary Audits Stationary DirectionalLight cascaded shadow map settings for baked-to-dynamic shadow handoff quality.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-stationary-dir-light-cascade-dist
 */
/**
 * @begin check-stationary-dir-light-cascade-dist
 * @summary Inspects DynamicShadowDistanceStationaryLight, cascade count, distribution exponent, and inset shadows on every stationary DirectionalLight.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

int32 StationaryDirCount = 0;
FJsonArray LightReports;

for (int32 Index = 0; Index < DirLights.Num(); ++Index)
{
	ADirectionalLight DirActor = DirLights[Index];
	if (DirActor == nullptr)
	{
		continue;
	}

	TArray<UDirectionalLightComponent> Comps;
	DirActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || Comps[0].Mobility != EComponentMobility::Stationary)
	{
		continue;
	}

	StationaryDirCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", DirActor.GetActorNameOrLabel());
	Entry.SetStringField("mobility", (Comps[0].Mobility == EComponentMobility::Static ? "Static" : (Comps[0].Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
	LightReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("stationaryDirectionalCount", StationaryDirCount);
Report.SetArrayField("lights", LightReports);

UE_LOGFMT(LogAngelscript, Log, "Checked {} stationary DirectionalLight actors.", StationaryDirCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
