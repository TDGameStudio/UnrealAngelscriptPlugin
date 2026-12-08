/**
 * @version v1
 * @summary Audit actors for detached USceneComponent instances that remain allocated without an attach parent or hierarchy participation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-detached-scene-components
 */
/**
 * @begin check-detached-scene-components
 * @summary Finds non-root USceneComponents with null attach parents across all world actors to identify forgotten dynamically created components.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for detached scene component audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalSceneComps = 0;
int32 DetachedCount = 0;
FJsonArray DetachedSamples;
TMap<FString, int32> DetachedByClass;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Owner.GetRootComponent();
	TArray<USceneComponent> SceneComps;
	Owner.GetComponentsByClass(SceneComps);

	for (int32 CompIdx = 0; CompIdx < SceneComps.Num(); ++CompIdx)
	{
		USceneComponent Comp = SceneComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalSceneComps += 1;
		if (Comp == RootComp)
		{
			continue;
		}

		if (Comp.GetAttachParent() == nullptr)
		{
			DetachedCount += 1;
			FString CompClass = Comp.GetClass().GetName().ToString();
			if (DetachedByClass.Contains(CompClass))
			{
				DetachedByClass[CompClass] = DetachedByClass[CompClass] + 1;
			}
			else
			{
				DetachedByClass.Add(CompClass, 1);
			}

			if (DetachedSamples.Num() < 40)
			{
				FJsonObject Sample;
				Sample.SetStringField("actor", Owner.GetActorNameOrLabel());
				Sample.SetStringField("component", Comp.GetName().ToString());
				Sample.SetStringField("class", CompClass);
				Sample.SetNumberField("childCount", Comp.GetNumChildrenComponents());
				DetachedSamples.AddObject(Sample);
			}
		}
	}
}

FJsonArray ClassSummary;
TArray<FString> DetachedByClassKeys;
DetachedByClass.GetKeys(DetachedByClassKeys);
for (int32 DetachedByClassIdx = 0; DetachedByClassIdx < DetachedByClassKeys.Num(); ++DetachedByClassIdx)
{
	FString Key = DetachedByClassKeys[DetachedByClassIdx];
	int32 Value = DetachedByClass[Key];
	FJsonObject Row;
	Row.SetStringField("componentClass", Key);
	Row.SetNumberField("detachedCount", Value);
	ClassSummary.AddObject(Row);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalSceneComponents", TotalSceneComps);
Report.SetNumberField("detachedComponentCount", DetachedCount);
Report.SetArrayField("detachedByClass", ClassSummary);
Report.SetArrayField("samples", DetachedSamples);

UE_LOGFMT(LogAngelscript, Log, "Detached scene component audit: {} orphaned non-root components out of {} total.", DetachedCount, TotalSceneComps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
