/**
 * @version v1
 * @summary Audit FTimerManager for stale paused timers and timers bound to invalid, pending-kill, or unbound UObject owners.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-stale-timer-manager-owners
 */
/**
 * @begin check-stale-timer-manager-owners
 * @summary Walks all live timers in FTimerManager to detect orphaned delegates, invalid UObject bindings, and long-paused timer accumulation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for orphaned timer owner audit.");
}

auto Timers = TimerDebug::GetActiveTimers(World);
int32 PausedCount = 0;
int32 InvalidOwnerCount = 0;
int32 UnboundLambdaCount = 0;
FJsonArray StaleSamples;

for (int32 Idx = 0; Idx < Timers.Num(); ++Idx)
{
	auto Timer = Timers[Idx];
	if (Timer.bIsPaused)
	{
		PausedCount += 1;
	}
	if (!Timer.bHasValidUObjectOwner && !Timer.bIsRawLambda)
	{
		InvalidOwnerCount += 1;
	}
	if (Timer.bIsRawLambda)
	{
		UnboundLambdaCount += 1;
	}

	if ((Timer.bIsPaused || !Timer.bHasValidUObjectOwner) && StaleSamples.Num() < 40)
	{
		FJsonObject Item;
		Item.SetStringField("ownerName", Timer.OwnerName);
		Item.SetStringField("delegateName", Timer.DelegateDebugName);
		Item.SetBoolField("isPaused", Timer.bIsPaused);
		Item.SetBoolField("hasValidOwner", Timer.bHasValidUObjectOwner);
		Item.SetBoolField("isRawLambda", Timer.bIsRawLambda);
		Item.SetNumberField("remainingSeconds", Timer.RemainingSeconds);
		StaleSamples.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalTimers", Timers.Num());
Report.SetNumberField("pausedTimerCount", PausedCount);
Report.SetNumberField("invalidOwnerTimerCount", InvalidOwnerCount);
Report.SetNumberField("rawLambdaTimerCount", UnboundLambdaCount);
Report.SetArrayField("staleSamples", StaleSamples);

UE_LOGFMT(LogAngelscript, Log, "Timer hygiene audit: {} paused, {} invalid-owner, {} raw-lambda timers out of {}.", PausedCount, InvalidOwnerCount, UnboundLambdaCount, Timers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
