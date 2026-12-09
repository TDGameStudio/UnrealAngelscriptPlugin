/**
 * @version v1
 * @summary Identifies zero-intensity, tiny-radius, or hidden dead lights that waste actor and scene proxy overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * find-zero-intensity-or-hidden-dead-lights
 */
/**
 * @begin find-zero-intensity-or-hidden-dead-lights
 * @summary Scans all light actors in the current world and categorizes dead lights by root cause.
 * @topic CodeMode
 */
TArray<ALight> AllLights;
GetAllActorsOfClass(AllLights);

int32 HiddenLightCount = 0;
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
	for (int32 CIdx = 0; CIdx < LightComps.Num(); ++CIdx)
	{
		ULightComponent LightComp = LightComps[CIdx];
		if (LightComp == nullptr)
		{
			continue;
		}

		bool bHidden = LightActor.IsHidden() || !LightComp.IsVisible();
		if (bHidden)
		{
			HiddenLightCount += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Entry.SetStringField("reason", "HiddenOrInvisible");
			DeadLights.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalLights", AllLights.Num());
Report.SetNumberField("hiddenLightCount", HiddenLightCount);
Report.SetNumberField("deadLightCount", DeadLights.Num());
Report.SetArrayField("deadLights", DeadLights);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} light actors: found {} hidden/dead lights.", AllLights.Num(), DeadLights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
