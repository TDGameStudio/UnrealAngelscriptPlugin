/**
 * @version v1
 * @summary Detects runtime ULevelStreaming sublevels stuck in Loading, MakingVisible, or Unloading states beyond a wall-clock budget.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LevelStreaming
 *
 * detect-stuck-loading-sublvls-over-time-budget
 */
/**
 * @begin detect-stuck-loading-sublvls-over-time-budget
 * @summary Queries internal ULevelStreaming state transition durations via LevelStreamingDebug to flag stalled async sublevel loads.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for stuck sublevel loading detection.");
}

const float32 MaxTransitionSeconds = 8.0f;
TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();

int32 TransitioningCount = 0;
int32 StuckCount = 0;
float32 LongestTransitionSec = 0.0f;
FJsonArray StuckSublevels;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	FString InternalState;
	float32 SecondsInState = 0.0f;
	int32 PendingAsyncPackages = 0;
	LevelStreamingDebug::GetLevelStateMetrics(Sublevel, InternalState, SecondsInState, PendingAsyncPackages);

	bool bIsTransitional = (InternalState == "Loading" || InternalState == "MakingVisible" || InternalState == "MakingInvisible" || InternalState == "Unloading");
	if (!bIsTransitional)
	{
		continue;
	}

	TransitioningCount += 1;
	if (SecondsInState > LongestTransitionSec)
	{
		LongestTransitionSec = SecondsInState;
	}

	if (SecondsInState > MaxTransitionSeconds)
	{
		StuckCount += 1;
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", Sublevel.GetWorldAssetPackageFName()));
		Item.SetStringField("internalState", InternalState);
		Item.SetNumberField("secondsInState", SecondsInState);
		Item.SetNumberField("pendingAsyncPackages", PendingAsyncPackages);
		StuckSublevels.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Sublevel {} stuck in {} for {}s.", Sublevel.GetWorldAssetPackageFName(), InternalState, SecondsInState);
	}
}

FJsonObject Report;
Report.SetNumberField("sublevelTotal", StreamingLevels.Num());
Report.SetNumberField("transitioningCount", TransitioningCount);
Report.SetNumberField("stuckCount", StuckCount);
Report.SetNumberField("maxTransitionBudgetSec", MaxTransitionSeconds);
Report.SetNumberField("longestTransitionSec", LongestTransitionSec);
Report.SetArrayField("stuckSublevels", StuckSublevels);

UE_LOGFMT(LogAngelscript, Log, "Stuck sublevel audit: {} of {} transitioning sublevels exceeded {}s.", StuckCount, TransitioningCount, MaxTransitionSeconds);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
