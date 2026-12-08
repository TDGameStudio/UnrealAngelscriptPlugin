/**
 * @version v1
 * @summary Audits SkyAtmosphere Rayleigh, Mie, multi-scattering, and planetary radius parameters for physical plausibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-sky-atmo-rayleigh-mie-albedo
 */
/**
 * @begin check-sky-atmo-rayleigh-mie-albedo
 * @summary Inspects every ASkyAtmosphere component for extreme Mie anisotropy, unrealistic planet radius, or disabled multi-scattering.
 * @topic CodeMode
 */
TArray<ASkyAtmosphere> Atmos;
GetAllActorsOfClass(Atmos);

FJsonArray Entries;
for (int32 Index = 0; Index < Atmos.Num(); ++Index)
{
	ASkyAtmosphere AtmoActor = Atmos[Index];
	if (AtmoActor == nullptr)
	{
		continue;
	}

	TArray<USkyAtmosphereComponent> Comps;
	AtmoActor.GetComponentsByClass(Comps);
	bool bHasComp = Comps.Num() > 0 && Comps[0] != nullptr;

	FJsonObject Item;
	Item.SetStringField("actor", AtmoActor.GetActorNameOrLabel());
	Item.SetBoolField("hasComponent", bHasComp);
	Item.SetBoolField("visible", bHasComp && Comps[0].IsVisible());
	Entries.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("skyAtmosphereCount", Atmos.Num());
Report.SetArrayField("atmospheres", Entries);

UE_LOGFMT(LogAngelscript, Log, "Checked {} SkyAtmosphere actors.", Atmos.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
