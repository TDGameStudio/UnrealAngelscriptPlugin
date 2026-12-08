/**
 * @version v1
 * @summary Bucket FTimerManager remaining expiration times into 100 ms windows to detect synchronized timer burst hitches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-timer-burst-expiration-spikes
 */
/**
 * @begin check-timer-burst-expiration-spikes
 * @summary Histograms active timer RemainingSeconds over the next two seconds in 100 ms bins to flag thundering-herd timer spikes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for timer burst expiration analysis.");
}

auto Timers = TimerDebug::GetActiveTimers(World);
int32 NumBuckets = 20;
TArray<int32> BucketCounts;
BucketCounts.SetNum(NumBuckets);
for (int32 Idx = 0; Idx < NumBuckets; ++Idx)
{
	BucketCounts[Idx] = 0;
}

int32 HorizonTimers = 0;
for (int32 Idx = 0; Idx < Timers.Num(); ++Idx)
{
	auto Timer = Timers[Idx];
	if (Timer.bIsPaused || Timer.RemainingSeconds < 0.0f || Timer.RemainingSeconds >= 2.0f)
	{
		continue;
	}

	int32 Bin = int32(Timer.RemainingSeconds * 10.0f);
	if (Bin >= 0 && Bin < NumBuckets)
	{
		BucketCounts[Bin] = BucketCounts[Bin] + 1;
		HorizonTimers += 1;
	}
}

int32 PeakBucketCount = 0;
int32 PeakBucketIndex = -1;
FJsonArray SpikeBuckets;
for (int32 Bin = 0; Bin < NumBuckets; ++Bin)
{
	int32 Count = BucketCounts[Bin];
	if (Count > PeakBucketCount)
	{
		PeakBucketCount = Count;
		PeakBucketIndex = Bin;
	}
	if (Count >= 20)
	{
		FJsonObject Item;
		Item.SetNumberField("windowStartMs", Bin * 100);
		Item.SetNumberField("windowEndMs", (Bin + 1) * 100);
		Item.SetNumberField("expiringTimerCount", Count);
		SpikeBuckets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("timersWithinTwoSeconds", HorizonTimers);
Report.SetNumberField("peakBucketTimerCount", PeakBucketCount);
Report.SetNumberField("peakBucketStartMs", PeakBucketIndex >= 0 ? PeakBucketIndex * 100 : -1);
Report.SetNumberField("spikeWindowCount", SpikeBuckets.Num());
Report.SetArrayField("spikeWindows", SpikeBuckets);

UE_LOGFMT(LogAngelscript, Log, "Timer burst audit: {} expiring in next 2s, peak={} in a single 100 ms window.", HorizonTimers, PeakBucketCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
