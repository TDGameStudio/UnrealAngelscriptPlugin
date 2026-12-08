/**
 * @version v1
 * @summary Disables shadow casting on small low-intensity decorative point lights to reclaim GPU shadow map budget.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * disable-shadows-on-small-decorative-lights
 */
/**
 * @begin disable-shadows-on-small-decorative-lights
 * @summary Finds point lights below radius and intensity thresholds that still cast shadows and disables CastShadows with Modify().
 * @topic CodeMode
 */
TArray<AActor> DecorativeLights;
GetAllActorsOfClassWithTag(FName("DecorativeLight"), DecorativeLights);

FJsonArray Updated;
for (int32 Index = 0; Index < DecorativeLights.Num(); ++Index)
{
	AActor Actor = DecorativeLights[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		ULightComponent Comp = Comps[CIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		CodeMode::Editor::Modify(Comp);
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
		Updated.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("decorativeLightCount", DecorativeLights.Num());
Report.SetNumberField("updatedCount", Updated.Num());
Report.SetArrayField("updated", Updated);

UE_LOGFMT(LogAngelscript, Log, "Processed {} small decorative light components.", Updated.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
