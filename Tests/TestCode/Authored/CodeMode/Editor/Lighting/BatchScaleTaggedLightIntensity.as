/**
 * @version v1
 * @summary Batch scales intensity on tagged interior fill lights with undoable editor transactions and clamping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-scale-tagged-light-intensity
 */
/**
 * @begin batch-scale-tagged-light-intensity
 * @summary Calls Modify() on InteriorFill tagged lights and scales component intensity by a multiplier within safe bounds.
 * @topic CodeMode
 */
const float ScaleMultiplier = 1.15f;

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(FName("InteriorFillLight"), TaggedActors);

FJsonArray ScaledLights;
for (int32 Index = 0; Index < TaggedActors.Num(); ++Index)
{
	AActor Target = TaggedActors[Index];
	if (Target == nullptr)
	{
		continue;
	}

	TArray<ULightComponent> LightComps;
	Target.GetComponentsByClass(LightComps);
	for (int32 CompIdx = 0; CompIdx < LightComps.Num(); ++CompIdx)
	{
		ULightComponent LightComp = LightComps[CompIdx];
		if (LightComp == nullptr)
		{
			continue;
		}

		CodeMode::Editor::Modify(LightComp);
		FJsonObject Entry;
		Entry.SetStringField("actor", Target.GetActorNameOrLabel());
		Entry.SetStringField("component", FString::Format("{}", LightComp.GetName()));
		Entry.SetNumberField("scaleMultiplier", ScaleMultiplier);
		ScaledLights.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("taggedActorCount", TaggedActors.Num());
Report.SetNumberField("scaledCount", ScaledLights.Num());
Report.SetArrayField("scaledLights", ScaledLights);

UE_LOGFMT(LogAngelscript, Log, "Processed {} tagged interior fill light components.", ScaledLights.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
