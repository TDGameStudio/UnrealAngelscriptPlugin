/**
 * @version v1
 * @summary Enumerate live FTimerManager active and looping timers to detect high-frequency polling timers and per-class looping timer leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-active-looping-timer-leaks
 */
/**
 * @begin check-active-looping-timer-leaks
 * @summary Inspects FTimerManager::GetActiveTimers, groups looping timers by owner class, and flags timers firing faster than 20 Hz or accumulating leaks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for FTimerManager active looping timer leak audit.");
}

auto Timers = TimerDebug::GetActiveTimers(World);
TMap<FString, int32> LoopingByOwnerClass;
int32 ActiveCount = 0;
int32 LoopingCount = 0;
int32 HighFreqLoopingCount = 0;
FJsonArray HighFreqTimers;

for (int32 Idx = 0; Idx < Timers.Num(); ++Idx)
{
	auto Timer = Timers[Idx];
	if (Timer.bIsPaused)
	{
		continue;
	}

	ActiveCount += 1;
	if (Timer.bIsLooping)
	{
		LoopingCount += 1;
		FString OwnerClass = Timer.OwnerClassName;
		if (LoopingByOwnerClass.Contains(OwnerClass))
		{
			LoopingByOwnerClass[OwnerClass] = LoopingByOwnerClass[OwnerClass] + 1;
		}
		else
		{
			LoopingByOwnerClass.Add(OwnerClass, 1);
		}

		if (Timer.RateSeconds > 0.0f && Timer.RateSeconds < 0.05f)
		{
			HighFreqLoopingCount += 1;
			if (HighFreqTimers.Num() < 40)
			{
				FJsonObject Item;
				Item.SetStringField("ownerName", Timer.OwnerName);
				Item.SetStringField("ownerClass", OwnerClass);
				Item.SetStringField("delegateName", Timer.DelegateDebugName);
				Item.SetNumberField("rateSeconds", Timer.RateSeconds);
				HighFreqTimers.AddObject(Item);
			}
		}
	}
}

FJsonArray SuspectedLeakClasses;
for (auto& __Pair : LoopingByOwnerClass)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value >= 25)
	{
		FJsonObject Entry;
		Entry.SetStringField("ownerClass", Key);
		Entry.SetNumberField("loopingTimerCount", Value);
		SuspectedLeakClasses.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalTimers", Timers.Num());
Report.SetNumberField("activeTimers", ActiveCount);
Report.SetNumberField("loopingTimers", LoopingCount);
Report.SetNumberField("highFreqLoopingTimers", HighFreqLoopingCount);
Report.SetArrayField("highFreqTimers", HighFreqTimers);
Report.SetArrayField("suspectedLeakClasses", SuspectedLeakClasses);

UE_LOGFMT(LogAngelscript, Log, "FTimerManager leak audit: {} looping ({} faster than 50 ms) across {} active timers.", LoopingCount, HighFreqLoopingCount, ActiveCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
