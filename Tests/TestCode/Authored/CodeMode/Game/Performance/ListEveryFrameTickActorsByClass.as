/**
 * @version v1
 * @summary Audit all runtime actors with ticking enabled and a zero tick interval, grouping counts by class and flagging over-budget classes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * list-every-frame-tick-actors-by-class
 */
/**
 * @begin list-every-frame-tick-actors-by-class
 * @summary Enumerates all AActors in the active world, filters every-frame tickers, aggregates counts per class, and reports classes exceeding the per-class threshold.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for every-frame ticking actor census.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> EveryFrameByClass;
TMap<FString, int32> ThrottledByClass;
int32 TotalTicking = 0;
int32 EveryFrameCount = 0;
int32 ThrottledCount = 0;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || !Actor.IsActorTickEnabled())
	{
		continue;
	}

	TotalTicking += 1;
	FString ClassName = Actor.GetClass() != nullptr ? Actor.GetClass().GetName().ToString() : "Unknown";
	float32 Interval = (Actor.GetRootComponent() != nullptr ? Actor.GetRootComponent().GetComponentTickInterval() : 0.0f);

	if (Interval <= 0.0f)
	{
		EveryFrameCount += 1;
		if (EveryFrameByClass.Contains(ClassName))
		{
			EveryFrameByClass[ClassName] = EveryFrameByClass[ClassName] + 1;
		}
		else
		{
			EveryFrameByClass.Add(ClassName, 1);
		}
	}
	else
	{
		ThrottledCount += 1;
		if (ThrottledByClass.Contains(ClassName))
		{
			ThrottledByClass[ClassName] = ThrottledByClass[ClassName] + 1;
		}
		else
		{
			ThrottledByClass.Add(ClassName, 1);
		}
	}
}

FJsonArray OverBudgetClasses;
int32 ClassBudgetLimit = 10;
TArray<FString> EveryFrameByClassKeys;
EveryFrameByClass.GetKeys(EveryFrameByClassKeys);
for (int32 EveryFrameByClassIdx = 0; EveryFrameByClassIdx < EveryFrameByClassKeys.Num(); ++EveryFrameByClassIdx)
{
	FString Key = EveryFrameByClassKeys[EveryFrameByClassIdx];
	int32 Value = EveryFrameByClass[Key];
	if (Value >= ClassBudgetLimit)
	{
		FJsonObject Entry;
		Entry.SetStringField("className", Key);
		Entry.SetNumberField("everyFrameCount", Value);
		int32 ThrottledForClass = ThrottledByClass.Contains(Key) ? ThrottledByClass[Key] : 0;
		Entry.SetNumberField("throttledCount", ThrottledForClass);
		OverBudgetClasses.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalActors", Actors.Num());
Report.SetNumberField("totalTickingActors", TotalTicking);
Report.SetNumberField("everyFrameActors", EveryFrameCount);
Report.SetNumberField("throttledActors", ThrottledCount);
Report.SetNumberField("uniqueEveryFrameClasses", EveryFrameByClass.Num());
Report.SetNumberField("overBudgetClassCount", OverBudgetClasses.Num());
Report.SetArrayField("overBudgetClasses", OverBudgetClasses);

UE_LOGFMT(LogAngelscript, Log, "Every-frame actor tick census: {} every-frame, {} throttled out of {} actors.", EveryFrameCount, ThrottledCount, Actors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
