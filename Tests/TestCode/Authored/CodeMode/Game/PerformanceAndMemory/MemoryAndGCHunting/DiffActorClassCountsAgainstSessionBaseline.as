/**
 * @version v1
 * @summary Compare current runtime actor class counts against a previously stored Code Mode session baseline to flag positive object growth.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * diff-actor-class-counts-against-session-baseline
 */
/**
 * @begin diff-actor-class-counts-against-session-baseline
 * @summary Reads the session actor baseline, computes per-class positive deltas in the live world, and reports suspected gameplay leak classes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor baseline diff.");
}

if (!CodeMode::SessionHas("LeakBaseline.ClassMap"))
{
	Throw("No LeakBaseline.ClassMap found in session; run baseline snapshot before diffing.");
}

FString SavedWorld = CodeMode::SessionGet("LeakBaseline.World");
FString RawMap = CodeMode::SessionGet("LeakBaseline.ClassMap");

TMap<FString, int32> BaselineCounts;
TArray<FString> Pairs;
RawMap.ParseIntoArray(Pairs, ";", true);
for (int32 PairIdx = 0; PairIdx < Pairs.Num(); ++PairIdx)
{
	FString Left;
	FString Right;
	if (Pairs[PairIdx].Split("=", Left, Right))
	{
		BaselineCounts.Add(Left, String::Conv_StringToInt(Right));
	}
}

TArray<AActor> CurrentActors;
GetAllActorsOfClass(CurrentActors);

TMap<FString, int32> CurrentCounts;
for (int32 Idx = 0; Idx < CurrentActors.Num(); ++Idx)
{
	AActor Current = CurrentActors[Idx];
	if (Current == nullptr)
	{
		continue;
	}

	FString ClassName = Current.GetClass().GetName();
	if (CurrentCounts.Contains(ClassName))
	{
		CurrentCounts[ClassName] = CurrentCounts[ClassName] + 1;
	}
	else
	{
		CurrentCounts.Add(ClassName, 1);
	}
}

FJsonArray GrownClasses;
int32 NetGrowth = 0;
for (auto Key, auto CurrentVal : CurrentCounts)
{
	int32 BaseVal = BaselineCounts.Contains(Key) ? BaselineCounts[Key] : 0;
	int32 Delta = CurrentVal - BaseVal;
	if (Delta > 0)
	{
		NetGrowth += Delta;
		FJsonObject Row;
		Row.SetStringField("className", Key);
		Row.SetNumberField("baseline", BaseVal);
		Row.SetNumberField("current", CurrentVal);
		Row.SetNumberField("delta", Delta);
		GrownClasses.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetStringField("baselineWorld", SavedWorld);
Report.SetStringField("currentWorld", World.GetName());
Report.SetNumberField("currentTotalActors", CurrentActors.Num());
Report.SetNumberField("grownClassCount", GrownClasses.Num());
Report.SetNumberField("totalPositiveDelta", NetGrowth);
Report.SetArrayField("grownClasses", GrownClasses);

if (NetGrowth > 0)
{
	Warning(f"Actor leak diff detected +{NetGrowth} actors across {GrownClasses.Num()} classes compared to baseline.");
}
else
{
	Log(f"Actor leak diff clean: zero positive per-class actor growth across {CurrentActors.Num()} live actors.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
