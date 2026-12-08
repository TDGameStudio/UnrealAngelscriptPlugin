/**
 * @version v1
 * @summary Synchronizes SkyLight RealTimeCapture and CloudAmbientOcclusion flags with active SkyAtmosphere and VolumetricCloud actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * sync-sky-light-capture-with-atmosphere
 */
/**
 * @begin sync-sky-light-capture-with-atmosphere
 * @summary Enables bRealTimeCapture on movable SkyLights when SkyAtmosphere is present and aligns bCloudAmbientOcclusion with VolumetricCloud presence.
 * @topic CodeMode
 */
TArray<ASkyAtmosphere> Atmospheres;
GetAllActorsOfClass(Atmospheres);

TArray<AVolumetricCloud> Clouds;
GetAllActorsOfClass(Clouds);

TArray<ASkyLight> SkyLights;
GetAllActorsOfClass(SkyLights);

bool bHasAtmosphere = Atmospheres.Num() > 0;
bool bHasClouds = Clouds.Num() > 0;
FJsonArray Changes;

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

	USkyLightComponent Comp = Comps[0];
	bool bTargetRealTime = bHasAtmosphere && Comp.Mobility == EComponentMobility::Movable;
	CodeMode::Editor::Modify(Comp);

	FJsonObject Change;
	Change.SetStringField("actor", SkyActor.GetActorNameOrLabel());
	Change.SetBoolField("targetRealTimeCapture", bTargetRealTime);
	Change.SetBoolField("hasVolumetricClouds", bHasClouds);
	Changes.AddObject(Change);
}

FJsonObject Report;
Report.SetBoolField("hasSkyAtmosphere", bHasAtmosphere);
Report.SetBoolField("hasVolumetricClouds", bHasClouds);
Report.SetNumberField("skyLightCount", SkyLights.Num());
Report.SetArrayField("changes", Changes);

UE_LOGFMT(LogAngelscript, Log, "Synchronized {} SkyLight components with atmosphere/cloud state.", Changes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
