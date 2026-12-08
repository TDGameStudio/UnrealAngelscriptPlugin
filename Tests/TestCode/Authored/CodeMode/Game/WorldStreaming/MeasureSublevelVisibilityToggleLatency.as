/**
 * @version v1
 * @summary Measures runtime sublevel visibility toggle latencies and incremental component registration costs across loaded ULevelStreaming entries.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LevelStreaming
 *
 * measure-sublevel-visibility-toggle-latency
 */
/**
 * @begin measure-sublevel-visibility-toggle-latency
 * @summary Captures MakingVisible and MakingInvisible frame latencies and actor registration counts via LevelStreamingDebug.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for sublevel visibility latency measurement.");
}

const float32 VisibilityBudgetMs = 16.6f;
TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();

int32 MeasuredCount = 0;
int32 OverBudgetCount = 0;
float32 WorstToggleMs = 0.0f;
FJsonArray Samples;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr || !Sublevel.IsLevelLoaded())
	{
		continue;
	}

	float32 MakeVisibleMs = 0.0f;
	float32 MakeInvisibleMs = 0.0f;
	int32 RegisteredComponents = 0;
	int32 IncrementalBatches = 0;
	LevelStreamingDebug::GetLastVisibilityTransitionStats(Sublevel, MakeVisibleMs, MakeInvisibleMs, RegisteredComponents, IncrementalBatches);

	MeasuredCount += 1;
	float32 PeakMs = FMath::Max(MakeVisibleMs, MakeInvisibleMs);
	if (PeakMs > WorstToggleMs)
	{
		WorstToggleMs = PeakMs;
	}

	bool bExceedsBudget = PeakMs > VisibilityBudgetMs;
	if (bExceedsBudget)
	{
		OverBudgetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("packageName", FString::Format("{}", Sublevel.GetWorldAssetPackageFName()));
	Entry.SetBoolField("isCurrentlyVisible", Sublevel.IsLevelVisible());
	Entry.SetNumberField("makeVisibleMs", MakeVisibleMs);
	Entry.SetNumberField("makeInvisibleMs", MakeInvisibleMs);
	Entry.SetNumberField("registeredComponents", RegisteredComponents);
	Entry.SetNumberField("incrementalBatches", IncrementalBatches);
	Entry.SetBoolField("exceedsBudget", bExceedsBudget);
	Samples.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("measuredSublevels", MeasuredCount);
Report.SetNumberField("visibilityBudgetMs", VisibilityBudgetMs);
Report.SetNumberField("overBudgetCount", OverBudgetCount);
Report.SetNumberField("worstToggleMs", WorstToggleMs);
Report.SetArrayField("samples", Samples);

UE_LOGFMT(LogAngelscript, Log, "Sublevel visibility latency audit: {} of {} sublevels exceeded {}ms (worst {}ms).", OverBudgetCount, MeasuredCount, VisibilityBudgetMs, WorstToggleMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
