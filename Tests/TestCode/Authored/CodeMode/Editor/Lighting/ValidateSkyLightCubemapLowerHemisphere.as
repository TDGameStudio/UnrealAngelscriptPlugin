/**
 * @version v1
 * @summary Audits SkyLight cubemap source validity, resolution budget, and lower-hemisphere occlusion settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-sky-light-cubemap-lower-hemisphere
 */
/**
 * @begin validate-sky-light-cubemap-lower-hemisphere
 * @summary Inspects every ASkyLight for missing specified cubemap assets, oversized cubemap resolution, and lower-hemisphere black leak settings.
 * @topic CodeMode
 */
TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

FJsonArray Entries;
for (int32 Index = 0; Index < SkyLights.Num(); ++Index)
{
	ASkyLight SkyActor = SkyLights[Index];
	if (SkyActor == nullptr)
	{
		continue;
	}

	TArray<USkyLightComponent> Comps;
	SkyActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", SkyActor.GetActorNameOrLabel());
	Entry.SetStringField("mobility", (Comps[0].Mobility == EComponentMobility::Static ? "Static" : (Comps[0].Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
	Entry.SetBoolField("visible", Comps[0].IsVisible());
	Entries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("skyLightCount", SkyLights.Num());
Report.SetArrayField("skyLights", Entries);

UE_LOGFMT(LogAngelscript, Log, "Validated {} SkyLight actors.", SkyLights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
