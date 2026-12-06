/**
 * @version v1
 * @summary Identifies zero-intensity, tiny-radius, or hidden dead lights that waste actor and scene proxy overhead.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * find-zero-intensity-or-hidden-dead-lights
 */
/**
 * @begin find-zero-intensity-or-hidden-dead-lights
 * @summary Scans all light actors in the current world and categorizes dead lights by root cause.
 * @topic CodeMode
 */
const float MinUsefulRadius = 10.0;

TArray<ALight> AllLights;
GetAllActorsOfClass(AllLights);

int32 ZeroIntensityCount = 0;
int32 HiddenLightCount = 0;
int32 DegenerateRadiusCount = 0;
FJsonArray DeadLights;

for (int32 Index = 0; Index < AllLights.Num(); ++Index)
{
	ALight LightActor = AllLights[Index];
	if (LightActor == nullptr)
	{
		continue;
	}

	TArray<ULightComponent> LightComps;
	LightActor.GetComponentsByClass(LightComps);
	for (int32 CompIdx = 0; CompIdx < LightComps.Num(); ++CompIdx)
	{
		ULightComponent LightComp = LightComps[CompIdx];
		if (LightComp == nullptr)
		{
			continue;
		}

		bool bHidden = LightActor.IsHidden() || !LightComp.IsVisible();
		bool bZeroIntensity = LightComp.Intensity <= 0.0;
		bool bTinyRadius = false;

		ULocalLightComponent LocalComp = Cast<ULocalLightComponent>(LightComp);
		if (LocalComp != nullptr && LocalComp.AttenuationRadius < MinUsefulRadius)
		{
			bTinyRadius = true;
		}

		if (!bHidden && !bZeroIntensity && !bTinyRadius)
		{
			continue;
		}

		FString Reason = "";
		if (bHidden)
		{
			HiddenLightCount += 1;
			Reason = "Hidden";
		}
		else if (bZeroIntensity)
		{
			ZeroIntensityCount += 1;
			Reason = "ZeroIntensity";
		}
		else if (bTinyRadius)
		{
			DegenerateRadiusCount += 1;
			Reason = "TinyAttenuationRadius";
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", LightActor.GetActorNameOrLabel());
		Entry.SetStringField("reason", Reason);
		Entry.SetNumberField("intensity", LightComp.Intensity);
		DeadLights.AddObject(Entry);
	}
}

int32 TotalDead = ZeroIntensityCount + HiddenLightCount + DegenerateRadiusCount;
Log(f"Scanned {AllLights.Num()} light actors: found {TotalDead} dead lights (hidden={HiddenLightCount}, zeroIntensity={ZeroIntensityCount}, tinyRadius={DegenerateRadiusCount}).");

FJsonObject Report;
Report.SetNumberField("scannedLightActors", AllLights.Num());
Report.SetNumberField("totalDeadLights", TotalDead);
Report.SetNumberField("hiddenCount", HiddenLightCount);
Report.SetNumberField("zeroIntensityCount", ZeroIntensityCount);
Report.SetNumberField("tinyRadiusCount", DegenerateRadiusCount);
Report.SetArrayField("deadLights", DeadLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
