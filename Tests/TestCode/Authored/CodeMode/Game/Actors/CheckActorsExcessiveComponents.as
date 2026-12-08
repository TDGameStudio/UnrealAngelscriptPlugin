/**
 * @version v1
 * @summary Audits level actors with excessive component counts that inflate spawn cost, transform propagation, and garbage collection traversal.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actors-excessive-components
 */
/**
 * @begin check-actors-excessive-components
 * @summary Counts total UActorComponent and USceneComponent instances per actor, reporting average counts, maximum count, and bloated outliers.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor component count audit.");
}

const int32 ComponentBudgetPerActor = 25;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalComponentsAcrossWorld = 0;
int32 MaxComponentsOnOneActor = 0;
FString HeaviestActorLabel = "";
FJsonArray BloatedActors;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> AllComps;
	Actor.GetComponentsByClass(AllComps);
	int32 CompCount = AllComps.Num();
	TotalComponentsAcrossWorld += CompCount;

	if (CompCount > MaxComponentsOnOneActor)
	{
		MaxComponentsOnOneActor = CompCount;
		HeaviestActorLabel = Actor.GetActorNameOrLabel();
	}

	if (CompCount > ComponentBudgetPerActor)
	{
		TArray<USceneComponent> SceneComps;
		Actor.GetComponentsByClass(SceneComps);

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
		Entry.SetNumberField("totalComponents", CompCount);
		Entry.SetNumberField("sceneComponents", SceneComps.Num());
		BloatedActors.AddObject(Entry);
	}
}

float64 AverageComponents = Actors.Num() > 0 ? float64(TotalComponentsAcrossWorld) / float64(Actors.Num()) : 0.0;

FJsonObject Report;
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("totalComponents", TotalComponentsAcrossWorld);
Report.SetNumberField("averageComponentsPerActor", AverageComponents);
Report.SetNumberField("budgetThreshold", ComponentBudgetPerActor);
Report.SetNumberField("maxComponentsOnOneActor", MaxComponentsOnOneActor);
Report.SetStringField("heaviestActor", HeaviestActorLabel);
Report.SetArrayField("bloatedActors", BloatedActors);

UE_LOGFMT(LogAngelscript, Log, "Component budget audit: avg={} comps/actor, max={} ({}), {} over budget.", AverageComponents, MaxComponentsOnOneActor, HeaviestActorLabel, BloatedActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
