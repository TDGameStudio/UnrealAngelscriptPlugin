/**
 * @version v1
 * @summary Disables unnecessary overlap event generation on InstancedFoliageActor primitive components with editor transaction support.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * fix-small-foliage-collision-overlap-flags
 */
/**
 * @begin fix-small-foliage-collision-overlap-flags
 * @summary Finds InstancedFoliageActor primitive components with GenerateOverlapEvents enabled, calls Modify() and SetGenerateOverlapEvents(false), and logs optimized components.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for foliage overlap optimization.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 InspectedFoliageComps = 0;
int32 DisabledOverlapCount = 0;
FJsonArray OptimizedComponents;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetClass() == nullptr)
	{
		continue;
	}

	if (!FString::Format("{}", Actor.GetClass().GetName()).Contains("InstancedFoliageActor"))
	{
		continue;
	}

	TArray<UPrimitiveComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		InspectedFoliageComps += 1;
		if (!Comp.GetGenerateOverlapEvents())
		{
			continue;
		}

		Comp.Modify();
		Comp.SetGenerateOverlapEvents(false);
		DisabledOverlapCount += 1;

		FJsonObject Item;
		Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Item.SetStringField("componentName", FString::Format("{}", Comp.GetName()));
		OptimizedComponents.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedFoliageComponents", InspectedFoliageComps);
Report.SetNumberField("disabledOverlapCount", DisabledOverlapCount);
Report.SetArrayField("optimizedComponents", OptimizedComponents);

UE_LOGFMT(LogAngelscript, Log, "Disabled GenerateOverlapEvents on {} of {} instanced foliage components.", DisabledOverlapCount, InspectedFoliageComps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
