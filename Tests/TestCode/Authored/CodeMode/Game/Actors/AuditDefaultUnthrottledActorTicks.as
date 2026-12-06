/**
 * @version v1
 * @summary Audits non-gameplay prop and environment actors that tick every single frame with a zero tick interval.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-default-unthrottled-actor-ticks
 */
/**
 * @begin audit-default-unthrottled-actor-ticks
 * @summary Filters out pawns, controllers, and game framework managers to flag static or decorative actors running unthrottled per-frame ticks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for unthrottled actor tick audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalTickingActors = 0;
int32 UnthrottledNonGameplayCount = 0;
TMap<FString, int32> PerClassCounts;
FJsonArray SampleOffenders;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || !Actor.IsActorTickEnabled())
	{
		continue;
	}

	TotalTickingActors += 1;

	if (Cast<APawn>(Actor) != nullptr || Cast<AController>(Actor) != nullptr || Cast<APlayerCameraManager>(Actor) != nullptr)
	{
		continue;
	}

	float32 Interval = Actor.GetActorTickInterval();
	if (Interval > 0.0f)
	{
		continue;
	}

	UnthrottledNonGameplayCount += 1;
	FString ClassName = f"{Actor.GetClass().GetName()}";
	int32 ExistingCount = 0;
	PerClassCounts.Find(ClassName, ExistingCount);
	PerClassCounts.Add(ClassName, ExistingCount + 1);

	if (SampleOffenders.Num() < 50)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("className", ClassName);
		Entry.SetBoolField("hasStaticMesh", Cast<AStaticMeshActor>(Actor) != nullptr);
		SampleOffenders.AddObject(Entry);
	}
}

FJsonObject ClassSummary;
for (auto Key, auto Value : PerClassCounts)
{
	ClassSummary.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("totalTickingActors", TotalTickingActors);
Report.SetNumberField("unthrottledNonGameplayCount", UnthrottledNonGameplayCount);
Report.SetObjectField("perClassCounts", ClassSummary);
Report.SetArrayField("sampleOffenders", SampleOffenders);

Log(f"Unthrottled tick audit: {UnthrottledNonGameplayCount} non-gameplay actors tick every frame out of {TotalTickingActors} ticking actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
