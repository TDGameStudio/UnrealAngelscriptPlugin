/**
 * @version v1
 * @summary Audit Iris UObjectReplicationBridge per-object poll frequencies to catch actors polling at frame rate unnecessarily.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-iris-object-poll-frequency-dist
 */
/**
 * @begin inspect-iris-object-poll-frequency-dist
 * @summary Inspect Iris poll frequencies assigned to replicated actors and flag non-player objects polling at or above 60 Hz.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Iris poll frequency audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr || NetDriver.GetReplicationSystem() == nullptr)
{
	Throw("Requires an active UNetDriver with Iris UReplicationSystem enabled.");
}

const float32 HighPollThresholdHz = 60.0f;
UReplicationSystem RepSystem = NetDriver.GetReplicationSystem();
TArray<FIrisPollFrequencyEntry> Entries;
IrisDebug::CollectObjectPollFrequencies(RepSystem, Entries);

int32 HighPollCount = 0;
int32 DirtyOnlyCount = 0;
TMap<FString, int32> HighPollByClass;
FJsonArray HighPollSamples;

for (int32 Index = 0; Index < Entries.Num(); ++Index)
{
	FIrisPollFrequencyEntry Entry = Entries[Index];
	if (Entry.PollFrequencyHz <= 0.0f)
	{
		DirtyOnlyCount += 1;
		continue;
	}

	if (Entry.PollFrequencyHz >= HighPollThresholdHz)
	{
		HighPollCount += 1;
		int32 Prev = 0;
		if (HighPollByClass.Find(Entry.ClassName, Prev))
		{
			HighPollByClass[Entry.ClassName] = Prev + 1;
		}
		else
		{
			HighPollByClass.Add(Entry.ClassName, 1);
		}

		if (HighPollSamples.Num() < 32)
		{
			FJsonObject Item;
			Item.SetStringField("object", Entry.ObjectName);
			Item.SetStringField("class", Entry.ClassName);
			Item.SetNumberField("pollFrequencyHz", Entry.PollFrequencyHz);
			HighPollSamples.AddObject(Item);
		}
	}
}

FJsonObject ClassHistogram;
for (auto& __Pair : HighPollByClass)
{
	auto ClassName = __Pair.Key;
	auto Count = __Pair.Value;
	ClassHistogram.SetNumberField(ClassName, Count);
}

FJsonObject Report;
Report.SetNumberField("totalIrisObjects", Entries.Num());
Report.SetNumberField("dirtyMarkedOnlyCount", DirtyOnlyCount);
Report.SetNumberField("highPollCount", HighPollCount);
Report.SetObjectField("highPollByClass", ClassHistogram);
Report.SetArrayField("highPollSamples", HighPollSamples);

UE_LOGFMT(LogAngelscript, Log, "Iris poll audit: {} objects, {} dirty-only, {} polling >= {} Hz.", Entries.Num(), DirtyOnlyCount, HighPollCount, HighPollThresholdHz);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
