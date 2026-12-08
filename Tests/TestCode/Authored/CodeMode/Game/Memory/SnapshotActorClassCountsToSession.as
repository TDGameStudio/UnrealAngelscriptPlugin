/**
 * @version v1
 * @summary Capture a baseline per-class actor and component count snapshot into Code Mode session storage for subsequent leak diffing.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snapshot-actor-class-counts-to-session
 */
/**
 * @begin snapshot-actor-class-counts-to-session
 * @summary Tallies live actors per UClass and total components in the current world, storing serialized baseline entries in CodeMode session keys.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor baseline snapshot.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> ClassCounts;
int32 TotalComponents = 0;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Current = Actors[Idx];
	if (Current == nullptr)
	{
		continue;
	}

	FString ClassName = Current.GetClass().GetName().ToString();
	if (ClassCounts.Contains(ClassName))
	{
		ClassCounts[ClassName] = ClassCounts[ClassName] + 1;
	}
	else
	{
		ClassCounts.Add(ClassName, 1);
	}

	TArray<UActorComponent> Comps;
	Current.GetComponentsByClass(Comps);
	TotalComponents += Comps.Num();
}

FString SerializedClasses;
FJsonArray ClassEntries;
TArray<FString> ClassCountsKeys;
ClassCounts.GetKeys(ClassCountsKeys);
for (int32 ClassCountsIdx = 0; ClassCountsIdx < ClassCountsKeys.Num(); ++ClassCountsIdx)
{
	FString Key = ClassCountsKeys[ClassCountsIdx];
	int32 Value = ClassCounts[Key];
	if (!SerializedClasses.IsEmpty())
	{
		SerializedClasses += ";";
	}
	SerializedClasses += FString::Format("{}={}", Key, Value);

	FJsonObject Entry;
	Entry.SetStringField("className", Key);
	Entry.SetNumberField("count", Value);
	ClassEntries.AddObject(Entry);
}

CodeMode::SessionSet("LeakBaseline.World", World.GetName().ToString());
CodeMode::SessionSet("LeakBaseline.TotalActors", FString::Format("{}", Actors.Num()));
CodeMode::SessionSet("LeakBaseline.TotalComponents", FString::Format("{}", TotalComponents));
CodeMode::SessionSet("LeakBaseline.ClassMap", SerializedClasses);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("uniqueClasses", ClassCounts.Num());
Report.SetArrayField("classes", ClassEntries);

UE_LOGFMT(LogAngelscript, Log, "Stored actor leak baseline in session: {} actors across {} classes and {} components.", Actors.Num(), ClassCounts.Num(), TotalComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
