/**
 * @version v1
 * @summary Batch scales intensity on tagged interior fill lights with undoable editor transactions and clamping.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * batch-scale-tagged-light-intensity
 */
/**
 * @begin batch-scale-tagged-light-intensity
 * @summary Calls Modify() on InteriorFill tagged lights and scales component intensity by a multiplier within safe bounds.
 * @topic CodeMode
 */
const float ScaleMultiplier = 0.85;
const float MinClampedIntensity = 50.0;
const float MaxClampedIntensity = 50000.0;

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(n"InteriorFill", TaggedActors);

int32 UpdatedCount = 0;
float SumBefore = 0.0;
float SumAfter = 0.0;
FJsonArray Changes;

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

		float OldIntensity = LightComp.Intensity;
		float NewIntensity = Math::Clamp(OldIntensity * ScaleMultiplier, MinClampedIntensity, MaxClampedIntensity);
		if (Math::Abs(NewIntensity - OldIntensity) < 0.01)
		{
			continue;
		}

		Target.Modify();
		LightComp.Modify();
		LightComp.SetIntensity(NewIntensity);

		SumBefore += OldIntensity;
		SumAfter += NewIntensity;
		UpdatedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", Target.GetActorNameOrLabel());
		Entry.SetNumberField("before", OldIntensity);
		Entry.SetNumberField("after", NewIntensity);
		Changes.AddObject(Entry);
	}
}

Log(f"Scaled {UpdatedCount} InteriorFill light components (total intensity {SumBefore} -> {SumAfter}).");

FJsonObject Report;
Report.SetNumberField("taggedActorCount", TaggedActors.Num());
Report.SetNumberField("updatedLightCount", UpdatedCount);
Report.SetNumberField("scaleMultiplier", ScaleMultiplier);
Report.SetNumberField("sumBefore", SumBefore);
Report.SetNumberField("sumAfter", SumAfter);
Report.SetArrayField("changes", Changes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
