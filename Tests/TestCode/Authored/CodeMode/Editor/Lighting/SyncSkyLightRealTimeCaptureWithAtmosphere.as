/**
 * @version v1
 * @summary Synchronizes SkyLight RealTimeCapture and CloudAmbientOcclusion flags with active SkyAtmosphere and VolumetricCloud actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * sync-sky-light-real-time-capture-with-atmosphere
 */
/**
 * @begin sync-sky-light-real-time-capture-with-atmosphere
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

int32 UpdatedCount = 0;
FJsonArray UpdatedLights;

for (int32 Index = 0; Index < SkyLights.Num(); ++Index)
{
	ASkyLight SkyActor = SkyLights[Index];
	if (SkyActor == nullptr || SkyActor.LightComponent == nullptr)
	{
		continue;
	}

	USkyLightComponent Comp = SkyActor.LightComponent;
	bool bNeedsChange = false;
	bool bTargetRealTime = bHasAtmosphere && Comp.Mobility == EComponentMobility::Movable;
	bool bTargetCloudAO = bHasClouds;

	if (Comp.bRealTimeCapture != bTargetRealTime)
	{
		bNeedsChange = true;
	}
	if (Comp.bCloudAmbientOcclusion != bTargetCloudAO)
	{
		bNeedsChange = true;
	}

	if (bNeedsChange)
	{
		SkyActor.Modify();
		Comp.Modify();
		Comp.SetRealTimeCapture(bTargetRealTime);
		Comp.bCloudAmbientOcclusion = bTargetCloudAO;
		UpdatedCount += 1;

		FJsonObject Change;
		Change.SetStringField("actor", SkyActor.GetActorNameOrLabel());
		Change.SetBoolField("realTimeCapture", bTargetRealTime);
		Change.SetBoolField("cloudAmbientOcclusion", bTargetCloudAO);
		UpdatedLights.AddObject(Change);
	}
}

Log(f"Synchronized {UpdatedCount} of {SkyLights.Num()} SkyLight actors (hasAtmosphere={bHasAtmosphere}, hasClouds={bHasClouds}).");

FJsonObject Report;
Report.SetBoolField("hasSkyAtmosphere", bHasAtmosphere);
Report.SetBoolField("hasVolumetricCloud", bHasClouds);
Report.SetNumberField("skyLightCount", SkyLights.Num());
Report.SetNumberField("updatedCount", UpdatedCount);
Report.SetArrayField("updatedLights", UpdatedLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
