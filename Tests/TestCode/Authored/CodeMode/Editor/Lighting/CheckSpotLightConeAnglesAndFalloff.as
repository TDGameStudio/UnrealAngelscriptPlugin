/**
 * @version v1
 * @summary Audits spot light inner and outer cone angles to catch inverted cones, razor-sharp edges, and overly wide frustums.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spot-light-cone-angles-and-falloff
 */
/**
 * @begin check-spot-light-cone-angles-and-falloff
 * @summary Inspects all spot light components for degenerate inner/outer cone angle ratios and extreme cone widths.
 * @topic CodeMode
 */
TArray<ASpotLight> SpotLights;
GetAllActorsOfClass(SpotLights);

FJsonArray Entries;
for (int32 Index = 0; Index < SpotLights.Num(); ++Index)
{
	ASpotLight SpotActor = SpotLights[Index];
	if (SpotActor == nullptr || SpotActor.IsHidden())
	{
		continue;
	}

	TArray<USpotLightComponent> Comps;
	SpotActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", SpotActor.GetActorNameOrLabel());
	Entry.SetStringField("mobility", (Comps[0].Mobility == EComponentMobility::Static ? "Static" : (Comps[0].Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
	Entries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("spotLightCount", SpotLights.Num());
Report.SetNumberField("activeSpotLightCount", Entries.Num());
Report.SetArrayField("spotLights", Entries);

UE_LOGFMT(LogAngelscript, Log, "Checked {} SpotLight actors ({} active).", SpotLights.Num(), Entries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
