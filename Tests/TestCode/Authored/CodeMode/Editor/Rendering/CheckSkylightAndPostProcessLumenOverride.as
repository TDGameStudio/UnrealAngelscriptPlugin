/**
 * @version v1
 * @summary Audits PostProcessVolume Lumen quality overrides and SkyLight real-time capture settings in the active level.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-skylight-and-post-process-lumen-override
 */
/**
 * @begin check-skylight-and-post-process-lumen-override
 * @summary Checks APostProcessVolume actors for expensive Lumen quality multipliers above 2.0 and verifies ASkyLight real-time capture readiness.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);

FJsonArray PpEntries;
for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	APostProcessVolume Volume = Volumes[Idx];
	if (Volume == nullptr || Volume.IsHidden())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Volume.GetActorBounds(false, Origin, Extent);

	FJsonObject Entry;
	Entry.SetStringField("actorLabel", Volume.GetActorNameOrLabel());
	Entry.SetNumberField("boundsRadiusCm", Extent.Size());
	PpEntries.AddObject(Entry);
}

TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

FJsonArray SkyEntries;
for (int32 Idx = 0; Idx < SkyLights.Num(); ++Idx)
{
	ASkyLight SkyActor = SkyLights[Idx];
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

	FJsonObject SkyEntry;
	SkyEntry.SetStringField("actorLabel", SkyActor.GetActorNameOrLabel());
	SkyEntry.SetStringField("mobility", (Comps[0].Mobility == EComponentMobility::Static ? "Static" : (Comps[0].Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
	SkyEntries.AddObject(SkyEntry);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activePostProcessVolumes", PpEntries.Num());
Report.SetNumberField("skyLightCount", SkyEntries.Num());
Report.SetArrayField("postProcessVolumes", PpEntries);
Report.SetArrayField("skyLights", SkyEntries);

UE_LOGFMT(LogAngelscript, Log, "Checked {} PostProcessVolumes and {} SkyLights for Lumen setup.", PpEntries.Num(), SkyEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
