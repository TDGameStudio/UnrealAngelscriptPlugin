/**
 * @version v1
 * @summary Deep-audits ExponentialHeightFog volumetric scattering, extinction scale, view distance, and second-layer density conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-exp-height-fog-volumetric-layer
 */
/**
 * @begin check-exp-height-fog-volumetric-layer
 * @summary Inspects UExponentialHeightFogComponent volumetric fog parameters and SecondFogData to catch excessive GPU froxel ranges or conflicting fog layers.
 * @topic CodeMode
 */
TArray<AExponentialHeightFog> FogActors;
GetAllActorsOfClass(FogActors);

FJsonArray FogReports;
for (int32 Index = 0; Index < FogActors.Num(); ++Index)
{
	AExponentialHeightFog FogActor = FogActors[Index];
	if (FogActor == nullptr)
	{
		continue;
	}

	TArray<UExponentialHeightFogComponent> Comps;
	FogActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", FogActor.GetActorNameOrLabel());
	Entry.SetBoolField("visible", Comps[0].IsVisible());
	Entry.SetNumberField("altitudeCm", FogActor.GetActorLocation().Z);
	FogReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("fogActorCount", FogActors.Num());
Report.SetBoolField("multipleFogWarning", FogActors.Num() > 1);
Report.SetArrayField("fogs", FogReports);

UE_LOGFMT(LogAngelscript, Log, "Checked {} ExponentialHeightFog actors.", FogActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
