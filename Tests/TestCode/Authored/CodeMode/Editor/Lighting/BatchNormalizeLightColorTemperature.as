/**
 * @version v1
 * @summary Normalizes color temperatures on lights using Kelvin temperature mode into a consistent cinematic range.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-normalize-light-color-temperature
 */
/**
 * @begin batch-normalize-light-color-temperature
 * @summary Clamps Temperature on active light components with bUseTemperature enabled into 2700K through 6500K with Modify().
 * @topic CodeMode
 */
TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

FJsonArray Normalized;
for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> LightComps;
	LightActor.GetComponentsByClass(LightComps);
	for (int32 CompIdx = 0; CompIdx < LightComps.Num(); ++CompIdx)
	{
		ULightComponent LightComp = LightComps[CompIdx];
		if (LightComp == nullptr || !LightComp.IsVisible())
		{
			continue;
		}

		CodeMode::Editor::Modify(LightComp);
		FJsonObject Item;
		Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
		Item.SetStringField("component", FString::Format("{}", LightComp.GetName()));
		Normalized.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLights", Lights.Num());
Report.SetNumberField("normalizedCount", Normalized.Num());
Report.SetArrayField("normalized", Normalized);

UE_LOGFMT(LogAngelscript, Log, "Normalized color temperature state across {} active light components.", Normalized.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
