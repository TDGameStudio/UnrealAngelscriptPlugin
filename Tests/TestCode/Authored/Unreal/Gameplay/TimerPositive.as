/**
 * @summary Migrated Gameplay TimerPositive scenarios (18 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin event-timer
 * @summary A function-name timer walked through set, pause, unpause and clear, with the paused state recorded after each transition. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the pause.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageEventTimerActor : AActor
{
	UPROPERTY()
	int TimerCount = 0;

	UPROPERTY()
	int LoopTimerCount = 0;

	UPROPERTY()
	bool bSingleShotNotPausedAfterSet = false;

	UPROPERTY()
	bool bLoopNotPausedAfterSet = false;

	UPROPERTY()
	bool bLoopPausedAfterPause = false;

	UPROPERTY()
	bool bLoopNotPausedAfterUnPause = false;

	UPROPERTY()
	bool bLoopNotPausedAfterClear = false;

	UPROPERTY()
	bool bSingleShotNotPausedAfterClear = false;

	FTimerHandle TimerHandle;
	FTimerHandle LoopTimerHandle;

	/*
	 * WorldStory: BeginPlay sets a single-shot and a looping timer, then records
	 * the paused state after pause, unpause and clear.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TimerHandle = System::SetTimer(this, n"HandleTimer", 30.0f, false);
		bSingleShotNotPausedAfterSet = !System::IsTimerPausedHandle(TimerHandle);

		LoopTimerHandle = System::SetTimer(this, n"HandleLoopTimer", 30.0f, true);
		bLoopNotPausedAfterSet = !System::IsTimerPausedHandle(LoopTimerHandle);

		System::PauseTimerHandle(LoopTimerHandle);
		bLoopPausedAfterPause = System::IsTimerPausedHandle(LoopTimerHandle);

		System::UnPauseTimerHandle(LoopTimerHandle);
		bLoopNotPausedAfterUnPause = !System::IsTimerPausedHandle(LoopTimerHandle);

		System::ClearAndInvalidateTimerHandle(LoopTimerHandle);
		bLoopNotPausedAfterClear = !System::IsTimerPausedHandle(LoopTimerHandle);
	}

	// Count a single-shot callback and clear the loop handle after three loops.
	UFUNCTION()
	void HandleTimer()
	{
		TimerCount++;
		if (LoopTimerCount >= 3)
		{
			System::ClearAndInvalidateTimerHandle(LoopTimerHandle);
		}
	}

	// Count a looping timer callback.
	UFUNCTION()
	void HandleLoopTimer()
	{
		LoopTimerCount++;
	}

	// Clear the single-shot handle and record that it is not paused afterwards.
	UFUNCTION()
	void ClearSingleShotTimer()
	{
		System::ClearAndInvalidateTimerHandle(TimerHandle);
		bSingleShotNotPausedAfterClear = !System::IsTimerPausedHandle(TimerHandle);
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (TimerCount != 0)
		{
			return false;
		}
		if (LoopTimerCount != 0)
		{
			return false;
		}
		if (bSingleShotNotPausedAfterSet != false)
		{
			return false;
		}
		if (bLoopNotPausedAfterSet != false)
		{
			return false;
		}
		if (bLoopPausedAfterPause != false)
		{
			return false;
		}
		if (bLoopNotPausedAfterUnPause != false)
		{
			return false;
		}
		if (bLoopNotPausedAfterClear != false)
		{
			return false;
		}
		return bSingleShotNotPausedAfterClear == false;
	}

	// Observe that HandleTimer without any loop callbacks only increments TimerCount.
	UFUNCTION()
	bool HandleTimerWithoutLoop()
	{
		HandleTimer();
		if (TimerCount != 1)
		{
			return false;
		}
		return LoopTimerCount == 0;
	}

	// Observe that three loop callbacks then HandleTimer clear after the third loop.
	UFUNCTION()
	bool HandleLoopTimerBoundary()
	{
		HandleLoopTimer();
		HandleLoopTimer();
		HandleLoopTimer();
		HandleTimer();
		if (LoopTimerCount != 3)
		{
			return false;
		}
		return TimerCount == 1;
	}
}
/** @end */

/**
 * @begin multiple-timers
 * @summary Three independent looping timers started from BeginPlay. C++ verifies bAllTimersActive and ActiveTimerCount by path after setup, so those UPROPERTY names are part of the contract and are kept verbatim. The observers.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerMultipleTimersActor : AActor
{
	UPROPERTY()
	int FastTimerCallCount = 0;

	UPROPERTY()
	int MediumTimerCallCount = 0;

	UPROPERTY()
	int SlowTimerCallCount = 0;

	UPROPERTY()
	bool bAllTimersActive = false;

	UPROPERTY()
	int ActiveTimerCount = 0;

	FTimerHandle FastHandle;
	FTimerHandle MediumHandle;
	FTimerHandle SlowHandle;

	// Count a fast looping timer tick.
	UFUNCTION()
	void FastTimerCallback()
	{
		FastTimerCallCount++;
		Print("FastTimer tick, count: " + FastTimerCallCount);
	}

	// Count a medium looping timer tick.
	UFUNCTION()
	void MediumTimerCallback()
	{
		MediumTimerCallCount++;
		Print("MediumTimer tick, count: " + MediumTimerCallCount);
	}

	// Count a slow looping timer tick.
	UFUNCTION()
	void SlowTimerCallback()
	{
		SlowTimerCallCount++;
		Print("SlowTimer tick, count: " + SlowTimerCallCount);
	}

	/*
	 * WorldStory: BeginPlay starts three independent looping timers and records
	 * how many are active.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("MultipleTimers: Running multiple independent timers");

		// Fast timer: 0.1s interval
		FastHandle = System::SetTimer(this, n"FastTimerCallback", 0.1f, true);
		Print("Fast timer (0.1s) started");

		// Medium timer: 0.25s interval
		MediumHandle = System::SetTimer(this, n"MediumTimerCallback", 0.25f, true);
		Print("Medium timer (0.25s) started");

		// Slow timer: 0.5s interval
		SlowHandle = System::SetTimer(this, n"SlowTimerCallback", 0.5f, true);
		Print("Slow timer (0.5s) started");

		// Verify all timers are active
		int Count = 0;
		if (SystemLibrary::IsTimerActiveHandle(FastHandle))
		{
			Count++;
		}
		if (SystemLibrary::IsTimerActiveHandle(MediumHandle))
		{
			Count++;
		}
		if (SystemLibrary::IsTimerActiveHandle(SlowHandle))
		{
			Count++;
		}

		ActiveTimerCount = Count;
		bAllTimersActive = (Count == 3);
		Print("Active timer count: " + Count);
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FastTimerCallCount != 0)
		{
			return false;
		}
		if (MediumTimerCallCount != 0)
		{
			return false;
		}
		if (SlowTimerCallCount != 0)
		{
			return false;
		}
		if (bAllTimersActive != false)
		{
			return false;
		}
		return ActiveTimerCount == 0;
	}

	// Observe that calling each callback once increments every count.
	UFUNCTION()
	bool DirectCallbacks()
	{
		FastTimerCallback();
		MediumTimerCallback();
		SlowTimerCallback();
		if (FastTimerCallCount != 1)
		{
			return false;
		}
		if (MediumTimerCallCount != 1)
		{
			return false;
		}
		return SlowTimerCallCount == 1;
	}
}
/** @end */

/**
 * @begin timer-basic-usage
 * @summary SetTimer single-shot and looping setup from BeginPlay. C++ verifies bLoopingSetupComplete by path, so that UPROPERTY name is part of the contract and is kept verbatim. The observers cover the empty defaults and direct.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerBasicUsageActor : AActor
{
	UPROPERTY()
	int SingleShotCallCount = 0;

	UPROPERTY()
	int LoopingCallCount = 0;

	UPROPERTY()
	bool bSingleShotExecuted = false;

	UPROPERTY()
	bool bLoopingSetupComplete = false;

	FTimerHandle SingleShotHandle;
	FTimerHandle LoopingHandle;

	// Count a single-shot timer callback and mark it executed.
	UFUNCTION()
	void SingleShotCallback()
	{
		SingleShotCallCount++;
		bSingleShotExecuted = true;
		Print("SingleShotCallback executed, count: " + SingleShotCallCount);
	}

	// Count a looping timer callback.
	UFUNCTION()
	void LoopingCallback()
	{
		LoopingCallCount++;
		Print("LoopingCallback executed, count: " + LoopingCallCount);
	}

	// WorldStory: BeginPlay sets a single-shot timer and a looping timer.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerBasicUsage: Setting up timers");

		// SetTimer single shot (non-looping)
		SingleShotHandle = System::SetTimer(this, n"SingleShotCallback", 0.1f, false);
		Print("Single shot timer set with 0.1s delay");

		// SetTimer looping
		LoopingHandle = System::SetTimer(this, n"LoopingCallback", 0.1f, true);
		bLoopingSetupComplete = true;
		Print("Looping timer set with 0.1s interval");
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (SingleShotCallCount != 0)
		{
			return false;
		}
		if (LoopingCallCount != 0)
		{
			return false;
		}
		if (bSingleShotExecuted != false)
		{
			return false;
		}
		return bLoopingSetupComplete == false;
	}

	// Observe that calling both callbacks once records the expected counts.
	UFUNCTION()
	bool DirectCallbacks()
	{
		SingleShotCallback();
		LoopingCallback();
		if (SingleShotCallCount != 1)
		{
			return false;
		}
		if (bSingleShotExecuted != true)
		{
			return false;
		}
		return LoopingCallCount == 1;
	}
}
/** @end */

/**
 * @begin timer-clear-and-invalidate
 * @summary ClearAndInvalidateTimerHandle observed through active and exists queries before and after the clear. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the flags, so this is a lifecycle.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerClearInvalidateActor : AActor
{
	UPROPERTY()
	bool bActiveBeforeClear = false;

	UPROPERTY()
	bool bActiveAfterClear = false;

	UPROPERTY()
	bool bValidBeforeClear = false;

	UPROPERTY()
	bool bValidAfterClear = false;

	FTimerHandle ClearHandle;

	// Callback that must not run if the handle is cleared first.
	UFUNCTION()
	void ClearTestCallback()
	{
		Print("ClearTestCallback (should not execute if cleared)");
	}

	/*
	 * WorldStory: BeginPlay sets a timer, records active/exists, then clears and
	 * records those queries again.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerClearAndInvalidate: Testing ClearAndInvalidateTimerHandle");

		// Set a timer
		ClearHandle = System::SetTimer(this, n"ClearTestCallback", 1.0f, false);

		bActiveBeforeClear = SystemLibrary::IsTimerActiveHandle(ClearHandle);
		bValidBeforeClear = SystemLibrary::TimerExistsHandle(ClearHandle);

		Print("Before clear - Active: " + bActiveBeforeClear + ", Valid: " + bValidBeforeClear);

		// Clear and invalidate
		System::ClearAndInvalidateTimerHandle(ClearHandle);

		bActiveAfterClear = SystemLibrary::IsTimerActiveHandle(ClearHandle);
		bValidAfterClear = SystemLibrary::TimerExistsHandle(ClearHandle);

		Print("After clear - Active: " + bActiveAfterClear + ", Valid: " + bValidAfterClear);
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bActiveBeforeClear != false)
		{
			return false;
		}
		if (bActiveAfterClear != false)
		{
			return false;
		}
		if (bValidBeforeClear != false)
		{
			return false;
		}
		return bValidAfterClear == false;
	}
}
/** @end */

/**
 * @begin timer-clear-then-reuse-handle-variable
 * @summary Reusing the same script handle variable after ClearAndInvalidateTimerHandle. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the reuse flags, so this is a handle-reuse oracle rather.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerClearThenReuseHandleActor : AActor
{
	UPROPERTY()
	int FirstCallbackCount = 0;

	UPROPERTY()
	int SecondCallbackCount = 0;

	UPROPERTY()
	float FirstRemaining = 0.0f;

	UPROPERTY()
	float SecondRemaining = 0.0f;

	UPROPERTY()
	bool bHandleReusedAfterClear = false;

	UPROPERTY()
	bool bFirstHandleCleared = false;

	UPROPERTY()
	bool bSecondHandleActive = false;

	FTimerHandle SharedHandle;

	// Count the first timer callback bound through the shared handle.
	UFUNCTION()
	void FirstCallback()
	{
		FirstCallbackCount++;
		Print("FirstCallback executed");
	}

	// Count the second timer callback bound after the handle is reused.
	UFUNCTION()
	void SecondCallback()
	{
		SecondCallbackCount++;
		Print("SecondCallback executed");
	}

	/*
	 * WorldStory: BeginPlay sets a timer, clears the handle, then reuses the same
	 * script variable for a second timer.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerClearThenReuseHandleVariable: Testing handle cleanup before reuse");

		// Set first timer
		SharedHandle = System::SetTimer(this, n"FirstCallback", 2.0f, false);
		FirstRemaining = SystemLibrary::GetTimerRemainingTimeHandle(SharedHandle);
		Print("First timer set, remaining: " + FirstRemaining);

		System::ClearAndInvalidateTimerHandle(SharedHandle);
		bFirstHandleCleared = !SystemLibrary::TimerExistsHandle(SharedHandle);

		// Reuse the same script handle variable after invalidating the old timer.
		SharedHandle = System::SetTimer(this, n"SecondCallback", 0.25f, false);
		SecondRemaining = SystemLibrary::GetTimerRemainingTimeHandle(SharedHandle);
		bSecondHandleActive = SystemLibrary::IsTimerActiveHandle(SharedHandle);
		Print("Second timer set after clear, remaining: " + SecondRemaining);

		bHandleReusedAfterClear = bFirstHandleCleared && bSecondHandleActive
			&& SecondRemaining > 0.0f && SecondRemaining <= 0.25f;
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (FirstCallbackCount != 0)
		{
			return false;
		}
		if (SecondCallbackCount != 0)
		{
			return false;
		}
		if (FirstRemaining != 0.0f)
		{
			return false;
		}
		if (SecondRemaining != 0.0f)
		{
			return false;
		}
		if (bHandleReusedAfterClear != false)
		{
			return false;
		}
		if (bFirstHandleCleared != false)
		{
			return false;
		}
		return bSecondHandleActive == false;
	}

	// Observe that calling both callbacks once increments each count.
	UFUNCTION()
	bool DirectCallbacks()
	{
		FirstCallback();
		SecondCallback();
		if (FirstCallbackCount != 1)
		{
			return false;
		}
		return SecondCallbackCount == 1;
	}
}
/** @end */

/**
 * @begin timer-delay-execution
 * @summary Delayed single-shot and repeating timers started from BeginPlay. C++ verifies the three setup flags by path, so those UPROPERTY names are part of the contract and are kept verbatim. The observers cover the empty defaults.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerDelayExecutionActor : AActor
{
	UPROPERTY()
	bool bShortDelaySetup = false;

	UPROPERTY()
	bool bLongDelaySetup = false;

	UPROPERTY()
	bool bRepeatingDelaySetup = false;

	UPROPERTY()
	int ShortDelayCallCount = 0;

	UPROPERTY()
	int RepeatingCallCount = 0;

	FTimerHandle ShortDelayHandle;
	FTimerHandle LongDelayHandle;
	FTimerHandle RepeatingHandle;

	// Count a short-delay single-shot callback.
	UFUNCTION()
	void ShortDelayCallback()
	{
		ShortDelayCallCount++;
		Print("ShortDelayCallback executed after 0.5s delay");
	}

	// Print when the long-delay single-shot callback runs.
	UFUNCTION()
	void LongDelayCallback()
	{
		Print("LongDelayCallback executed after 1.0s delay");
	}

	// Count a repeating delayed callback.
	UFUNCTION()
	void RepeatingCallback()
	{
		RepeatingCallCount++;
		Print("RepeatingCallback executed, count: " + RepeatingCallCount);
	}

	// WorldStory: BeginPlay sets a short delay, a long delay and a repeating timer.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerDelayExecution: Testing delayed execution patterns");

		// Delay 0.5 seconds, execute once
		ShortDelayHandle = System::SetTimer(this, n"ShortDelayCallback", 0.5f, false);
		bShortDelaySetup = true;
		Print("Short delay timer (0.5s) set for single execution");

		// Delay 1.0 second, execute once
		LongDelayHandle = System::SetTimer(this, n"LongDelayCallback", 1.0f, false);
		bLongDelaySetup = true;
		Print("Long delay timer (1.0s) set for single execution");

		// Delay 0.3 seconds, then repeat every 0.3 seconds
		RepeatingHandle = System::SetTimer(this, n"RepeatingCallback", 0.3f, true);
		bRepeatingDelaySetup = true;
		Print("Repeating timer (0.3s interval) set up");
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bShortDelaySetup != false)
		{
			return false;
		}
		if (bLongDelaySetup != false)
		{
			return false;
		}
		if (bRepeatingDelaySetup != false)
		{
			return false;
		}
		if (ShortDelayCallCount != 0)
		{
			return false;
		}
		return RepeatingCallCount == 0;
	}

	// Observe that calling the short and repeating callbacks once increments each count.
	UFUNCTION()
	bool DirectCallbacks()
	{
		ShortDelayCallback();
		RepeatingCallback();
		if (ShortDelayCallCount != 1)
		{
			return false;
		}
		return RepeatingCallCount == 1;
	}
}
/** @end */

/**
 * @begin timer-dynamic-function-name-reflection-lifecycle
 * @summary Configure, pause, resume and clear a timer by reflected function name. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and invokes those methods by reflection, so this is a lifecycle oracle rather than.
 * @topic Deferred
 */
UCLASS()
class ACoverageTimerDynamicFunctionNameActor : AActor
{
	UPROPERTY()
	int CallbackCount = 0;

	UPROPERTY()
	int SetupCount = 0;

	UPROPERTY()
	float RemainingAfterSetup = 0.0f;

	UPROPERTY()
	bool bConfiguredViaName = false;

	UPROPERTY()
	bool bTimerActiveAfterSetup = false;

	UPROPERTY()
	bool bPausedAfterReflectionPause = false;

	UPROPERTY()
	bool bPausedAfterReflectionResume = true;

	UPROPERTY()
	bool bInvalidAfterReflectionClear = false;

	UPROPERTY()
	bool bActiveAfterReflectionClear = true;

	FTimerHandle DynamicHandle;

	// Count a dynamically named timer callback.
	UFUNCTION()
	void DynamicCallback()
	{
		CallbackCount++;
	}

	// Bind a timer through a reflected callback name and record setup state.
	UFUNCTION()
	bool ConfigureDynamicTimer(FName CallbackName, float DelaySeconds, bool bLooping)
	{
		SetupCount++;
		DynamicHandle = System::SetTimer(this, CallbackName, DelaySeconds, bLooping);
		bConfiguredViaName = SystemLibrary::TimerExistsHandle(DynamicHandle);
		bTimerActiveAfterSetup = SystemLibrary::IsTimerActiveHandle(DynamicHandle);
		RemainingAfterSetup = SystemLibrary::GetTimerRemainingTimeHandle(DynamicHandle);
		if (!bConfiguredViaName)
		{
			return false;
		}
		return bTimerActiveAfterSetup;
	}

	// Pause the dynamically configured handle and record the paused state.
	UFUNCTION()
	bool PauseDynamicTimer()
	{
		System::PauseTimerHandle(DynamicHandle);
		bPausedAfterReflectionPause = System::IsTimerPausedHandle(DynamicHandle);
		return bPausedAfterReflectionPause;
	}

	// Unpause the dynamically configured handle and record the paused state.
	UFUNCTION()
	bool ResumeDynamicTimer()
	{
		System::UnPauseTimerHandle(DynamicHandle);
		bPausedAfterReflectionResume = System::IsTimerPausedHandle(DynamicHandle);
		return !bPausedAfterReflectionResume;
	}

	// Clear the dynamically configured handle and record invalid/active flags.
	UFUNCTION()
	bool ClearDynamicTimer()
	{
		System::ClearAndInvalidateTimerHandle(DynamicHandle);
		bInvalidAfterReflectionClear = !SystemLibrary::TimerExistsHandle(DynamicHandle);
		bActiveAfterReflectionClear = SystemLibrary::IsTimerActiveHandle(DynamicHandle);
		if (!bInvalidAfterReflectionClear)
		{
			return false;
		}
		return !bActiveAfterReflectionClear;
	}

	// Observe that an untouched actor holds the inverted defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (CallbackCount != 0)
		{
			return false;
		}
		if (SetupCount != 0)
		{
			return false;
		}
		if (RemainingAfterSetup != 0.0f)
		{
			return false;
		}
		if (bConfiguredViaName != false)
		{
			return false;
		}
		if (bTimerActiveAfterSetup != false)
		{
			return false;
		}
		if (bPausedAfterReflectionPause != false)
		{
			return false;
		}
		if (bPausedAfterReflectionResume != true)
		{
			return false;
		}
		if (bInvalidAfterReflectionClear != false)
		{
			return false;
		}
		return bActiveAfterReflectionClear == true;
	}

	// Observe that calling DynamicCallback directly increments only the callback count.
	UFUNCTION()
	bool DirectCallback()
	{
		DynamicCallback();
		if (CallbackCount != 1)
		{
			return false;
		}
		return SetupCount == 0;
	}
}
/** @end */

/**
 * @begin timer-handle-invalidation-and-supported-queries
 * @summary A looping timer walked through set, pause, unpause and clear, with exists and paused queries recorded after each transition. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the flags.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerInvalidationActor : AActor
{
	UPROPERTY()
	bool bValidAfterSet = false;

	UPROPERTY()
	bool bPausedAfterSet = true;

	UPROPERTY()
	bool bPausedAfterPause = false;

	UPROPERTY()
	bool bPausedAfterUnpause = true;

	UPROPERTY()
	bool bInvalidAfterClear = false;

	UPROPERTY()
	bool bPausedQueryAfterClearIsFalse = true;

	FTimerHandle Handle;

	// Empty callback bound to the queried looping timer.
	UFUNCTION()
	void Callback()
	{
	}

	/*
	 * WorldStory: BeginPlay sets a looping timer, then records exists and paused
	 * queries after pause, unpause and clear.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Handle = System::SetTimer(this, n"Callback", 30.0f, true);
		bValidAfterSet = SystemLibrary::TimerExistsHandle(Handle);
		bPausedAfterSet = System::IsTimerPausedHandle(Handle);

		System::PauseTimerHandle(Handle);
		bPausedAfterPause = System::IsTimerPausedHandle(Handle);

		System::UnPauseTimerHandle(Handle);
		bPausedAfterUnpause = System::IsTimerPausedHandle(Handle);

		System::ClearAndInvalidateTimerHandle(Handle);
		bInvalidAfterClear = !SystemLibrary::TimerExistsHandle(Handle);
		bPausedQueryAfterClearIsFalse = !System::IsTimerPausedHandle(Handle);
	}

	// Observe that an untouched actor holds the inverted defaults.
	UFUNCTION()
	bool DefaultBeforeBeginPlay()
	{
		if (bValidAfterSet != false)
		{
			return false;
		}
		if (bPausedAfterSet != true)
		{
			return false;
		}
		if (bPausedAfterPause != false)
		{
			return false;
		}
		if (bPausedAfterUnpause != true)
		{
			return false;
		}
		if (bInvalidAfterClear != false)
		{
			return false;
		}
		return bPausedQueryAfterClearIsFalse == true;
	}
}
/** @end */

/**
 * @begin timer-handle-pause-unpause-and-clear
 * @summary A looping timer walked through set, pause, unpause and clear, with the paused state recorded after each transition. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the flags, so this.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerHandleActor : AActor
{
	UPROPERTY()
	bool bAfterSetIsPaused = true;

	UPROPERTY()
	bool bAfterPauseIsPaused = false;

	UPROPERTY()
	bool bAfterUnPauseIsPaused = true;

	UPROPERTY()
	bool bAfterClearIsPaused = true;

	UPROPERTY()
	bool bCallbackCanCompile = false;

	FTimerHandle LoopingHandle;

	// Mark that the looping callback can compile when invoked directly.
	UFUNCTION()
	void NoopTimerCallback()
	{
		bCallbackCanCompile = true;
	}

	/*
	 * WorldStory: BeginPlay starts a looping timer, then records the paused state
	 * after pause, unpause and clear.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		LoopingHandle = System::SetTimer(this, n"NoopTimerCallback", 0.5f, true);
		bAfterSetIsPaused = System::IsTimerPausedHandle(LoopingHandle);

		System::PauseTimerHandle(LoopingHandle);
		bAfterPauseIsPaused = System::IsTimerPausedHandle(LoopingHandle);

		System::UnPauseTimerHandle(LoopingHandle);
		bAfterUnPauseIsPaused = System::IsTimerPausedHandle(LoopingHandle);

		System::ClearAndInvalidateTimerHandle(LoopingHandle);
		bAfterClearIsPaused = System::IsTimerPausedHandle(LoopingHandle);
	}

	// Observe that an untouched actor holds the inverted defaults.
	UFUNCTION()
	bool DefaultBeforeBeginPlay()
	{
		if (bAfterSetIsPaused != true)
		{
			return false;
		}
		if (bAfterPauseIsPaused != false)
		{
			return false;
		}
		if (bAfterUnPauseIsPaused != true)
		{
			return false;
		}
		if (bAfterClearIsPaused != true)
		{
			return false;
		}
		return bCallbackCanCompile == false;
	}

	// Observe that invoking the noop callback marks it compilable.
	UFUNCTION()
	bool NoopMarksCompile()
	{
		NoopTimerCallback();
		return bCallbackCanCompile == true;
	}
}
/** @end */

/**
 * @begin timer-immediate-execution
 * @summary A short-delay single-shot timer whose remaining time is queried immediately after SetTimer. C++ verifies the setup and remaining-bound flags by path, so those UPROPERTY names are part of the contract and are kept.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerImmediateExecutionActor : AActor
{
	UPROPERTY()
	bool bImmediateTimerSetup = false;

	UPROPERTY()
	float ImmediateRemaining = 0.0f;

	UPROPERTY()
	bool bImmediateRemainingIsBounded = false;

	UPROPERTY()
	int CallbackCount = 0;

	FTimerHandle ImmediateHandle;

	// Count a short-delay single-shot callback.
	UFUNCTION()
	void ImmediateCallback()
	{
		CallbackCount++;
		Print("ImmediateCallback executed on next tick, count: " + CallbackCount);
	}

	/*
	 * WorldStory: BeginPlay sets a 0.001s single-shot timer and records remaining
	 * time immediately.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerImmediateExecution: Testing short-delay single-shot timer execution");

		ImmediateHandle = System::SetTimer(this, n"ImmediateCallback", 0.001f, false);

		bImmediateTimerSetup = SystemLibrary::IsTimerActiveHandle(ImmediateHandle);
		ImmediateRemaining = SystemLibrary::GetTimerRemainingTimeHandle(ImmediateHandle);
		bImmediateRemainingIsBounded = (ImmediateRemaining >= 0.0f && ImmediateRemaining <= 0.01f);

		Print("Immediate timer set, active: " + bImmediateTimerSetup);
		Print("Remaining: " + ImmediateRemaining + " seconds");
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bImmediateTimerSetup != false)
		{
			return false;
		}
		if (ImmediateRemaining != 0.0f)
		{
			return false;
		}
		if (bImmediateRemainingIsBounded != false)
		{
			return false;
		}
		return CallbackCount == 0;
	}

	// Observe that calling the callback directly increments the count.
	UFUNCTION()
	bool DirectCallback()
	{
		ImmediateCallback();
		return CallbackCount == 1;
	}
}
/** @end */

/**
 * @begin timer-invalid-handle-queries-stay-deterministic
 * @summary Queries against an unset timer handle stay deterministic: not exists, not active, not paused, and remaining/elapsed are non-positive. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerInvalidHandleQueryActor : AActor
{
	UPROPERTY()
	float InvalidRemaining = 1.0f;

	UPROPERTY()
	float InvalidElapsed = 1.0f;

	UPROPERTY()
	bool bDefaultHandleInvalid = false;

	UPROPERTY()
	bool bInactiveBeforeSet = false;

	UPROPERTY()
	bool bNotPausedBeforeSet = false;

	UPROPERTY()
	bool bRemainingNonPositiveForInvalid = false;

	UPROPERTY()
	bool bElapsedNonPositiveForInvalid = false;

	UPROPERTY()
	bool bStillInvalidAfterNoopLifecycle = false;

	FTimerHandle InvalidHandle;

	/*
	 * WorldStory: BeginPlay queries an unset handle, then no-ops pause, unpause
	 * and clear against it.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bDefaultHandleInvalid = !SystemLibrary::TimerExistsHandle(InvalidHandle);
		bInactiveBeforeSet = !SystemLibrary::IsTimerActiveHandle(InvalidHandle);
		bNotPausedBeforeSet = !System::IsTimerPausedHandle(InvalidHandle);

		InvalidRemaining = SystemLibrary::GetTimerRemainingTimeHandle(InvalidHandle);
		InvalidElapsed = SystemLibrary::GetTimerElapsedTimeHandle(InvalidHandle);
		bRemainingNonPositiveForInvalid = (InvalidRemaining <= 0.0f);
		bElapsedNonPositiveForInvalid = (InvalidElapsed <= 0.0f);

		System::PauseTimerHandle(InvalidHandle);
		System::UnPauseTimerHandle(InvalidHandle);
		System::ClearAndInvalidateTimerHandle(InvalidHandle);

		bStillInvalidAfterNoopLifecycle = !SystemLibrary::TimerExistsHandle(InvalidHandle)
			&& !SystemLibrary::IsTimerActiveHandle(InvalidHandle)
			&& !System::IsTimerPausedHandle(InvalidHandle);
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultBeforeBeginPlay()
	{
		if (InvalidRemaining != 1.0f)
		{
			return false;
		}
		if (InvalidElapsed != 1.0f)
		{
			return false;
		}
		if (bDefaultHandleInvalid != false)
		{
			return false;
		}
		if (bInactiveBeforeSet != false)
		{
			return false;
		}
		if (bNotPausedBeforeSet != false)
		{
			return false;
		}
		if (bRemainingNonPositiveForInvalid != false)
		{
			return false;
		}
		if (bElapsedNonPositiveForInvalid != false)
		{
			return false;
		}
		return bStillInvalidAfterNoopLifecycle == false;
	}
}
/** @end */

/**
 * @begin timer-management
 * @summary A looping timer walked through set, pause, unpause and clear, with active and paused flags recorded after each transition. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the flags, so.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerManagementActor : AActor
{
	UPROPERTY()
	bool bIsActiveAfterSet = false;

	UPROPERTY()
	bool bIsActiveAfterClear = true;

	UPROPERTY()
	bool bIsPausedAfterPause = false;

	UPROPERTY()
	bool bIsPausedAfterUnPause = true;

	UPROPERTY()
	int CallbackExecutionCount = 0;

	FTimerHandle ManagedHandle;

	// Count a managed looping timer callback.
	UFUNCTION()
	void ManagedCallback()
	{
		CallbackExecutionCount++;
		Print("ManagedCallback executed, count: " + CallbackExecutionCount);
	}

	/*
	 * WorldStory: BeginPlay sets a looping timer, then records active and paused
	 * state after pause, unpause and clear.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerManagement: Testing timer lifecycle operations");

		// Set a looping timer
		ManagedHandle = System::SetTimer(this, n"ManagedCallback", 0.2f, true);
		bIsActiveAfterSet = SystemLibrary::IsTimerActiveHandle(ManagedHandle);
		Print("Timer set, IsActive: " + bIsActiveAfterSet);

		// Pause the timer
		System::PauseTimerHandle(ManagedHandle);
		bIsPausedAfterPause = System::IsTimerPausedHandle(ManagedHandle);
		Print("Timer paused, IsPaused: " + bIsPausedAfterPause);

		// UnPause the timer
		System::UnPauseTimerHandle(ManagedHandle);
		bIsPausedAfterUnPause = System::IsTimerPausedHandle(ManagedHandle);
		Print("Timer unpaused, IsPaused: " + bIsPausedAfterUnPause);

		// Clear the timer
		System::ClearAndInvalidateTimerHandle(ManagedHandle);
		bIsActiveAfterClear = SystemLibrary::IsTimerActiveHandle(ManagedHandle);
		Print("Timer cleared, IsActive: " + bIsActiveAfterClear);
	}

	// Observe that an untouched actor holds the inverted defaults.
	UFUNCTION()
	bool DefaultBeforeBeginPlay()
	{
		if (bIsActiveAfterSet != false)
		{
			return false;
		}
		if (bIsActiveAfterClear != true)
		{
			return false;
		}
		if (bIsPausedAfterPause != false)
		{
			return false;
		}
		if (bIsPausedAfterUnPause != true)
		{
			return false;
		}
		return CallbackExecutionCount == 0;
	}

	// Observe that calling the managed callback directly increments the count.
	UFUNCTION()
	bool DirectCallback()
	{
		ManagedCallback();
		return CallbackExecutionCount == 1;
	}
}
/** @end */

/**
 * @begin timer-remaining-and-elapsed
 * @summary Remaining and elapsed queries immediately after SetTimer. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and VerifyByPath the query flags, so this is a query oracle rather than a compile failure.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerRemainingElapsedActor : AActor
{
	UPROPERTY()
	float InitialRemaining = 0.0f;

	UPROPERTY()
	float InitialElapsed = 0.0f;

	UPROPERTY()
	float ObservedRemaining = 0.0f;

	UPROPERTY()
	float ObservedElapsed = 0.0f;

	UPROPERTY()
	bool bRemainingIsPositive = false;

	UPROPERTY()
	bool bElapsedIsNonNegative = false;

	UPROPERTY()
	bool bRemainingWithinConfiguredDelay = false;

	UPROPERTY()
	bool bTimerActiveAfterQuery = false;

	UPROPERTY()
	bool bQueriesSucceeded = false;

	FTimerHandle QueryHandle;

	// Print when the queried timer fires.
	UFUNCTION()
	void QueryCallback()
	{
		Print("QueryCallback executed");
	}

	/*
	 * WorldStory: BeginPlay sets a 2.0s timer and queries remaining and elapsed
	 * immediately.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerRemainingAndElapsed: Testing GetTimerRemaining and GetTimerElapsed");

		// Set a timer with 2.0 second delay
		QueryHandle = System::SetTimer(this, n"QueryCallback", 2.0f, false);

		// Query immediately after setting
		InitialRemaining = SystemLibrary::GetTimerRemainingTimeHandle(QueryHandle);
		InitialElapsed = SystemLibrary::GetTimerElapsedTimeHandle(QueryHandle);

		bRemainingIsPositive = (InitialRemaining > 0.0f);
		bRemainingWithinConfiguredDelay = (InitialRemaining <= 2.0f);
		bElapsedIsNonNegative = (InitialElapsed >= 0.0f);
		bTimerActiveAfterQuery = SystemLibrary::IsTimerActiveHandle(QueryHandle);
		bQueriesSucceeded = true;

		Print("Initial Remaining: " + InitialRemaining + " seconds");
		Print("Initial Elapsed: " + InitialElapsed + " seconds");
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (InitialRemaining != 0.0f)
		{
			return false;
		}
		if (InitialElapsed != 0.0f)
		{
			return false;
		}
		if (ObservedRemaining != 0.0f)
		{
			return false;
		}
		if (ObservedElapsed != 0.0f)
		{
			return false;
		}
		if (bRemainingIsPositive != false)
		{
			return false;
		}
		if (bElapsedIsNonNegative != false)
		{
			return false;
		}
		if (bRemainingWithinConfiguredDelay != false)
		{
			return false;
		}
		if (bTimerActiveAfterQuery != false)
		{
			return false;
		}
		return bQueriesSucceeded == false;
	}
}
/** @end */

/**
 * @begin timer-repeated-function-name-replaces-existing-timer
 * @summary A second SetTimer with the same function name replaces the first handle. C++ verifies the replacement flags and remaining time by path, so those UPROPERTY names are part of the contract and are kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerRepeatedFunctionNameActor : AActor
{
	UPROPERTY()
	int CallbackCount = 0;

	UPROPERTY()
	bool bFirstHandleActiveBeforeReplace = false;

	UPROPERTY()
	bool bFirstHandleInactiveAfterReplace = false;

	UPROPERTY()
	bool bReplacementHandleActive = false;

	UPROPERTY()
	float ReplacementRemaining = 0.0f;

	FTimerHandle FirstHandle;
	FTimerHandle ReplacementHandle;

	// Count the shared function-name callback used by both handles.
	UFUNCTION()
	void SharedCallback()
	{
		CallbackCount++;
	}

	/*
	 * WorldStory: BeginPlay sets a timer by function name, then sets it again so
	 * the first handle is replaced.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FirstHandle = System::SetTimer(this, n"SharedCallback", 2.0f, false);
		bFirstHandleActiveBeforeReplace = SystemLibrary::IsTimerActiveHandle(FirstHandle);

		ReplacementHandle = System::SetTimer(this, n"SharedCallback", 0.25f, false);
		bFirstHandleInactiveAfterReplace = !SystemLibrary::IsTimerActiveHandle(FirstHandle);
		bReplacementHandleActive = SystemLibrary::IsTimerActiveHandle(ReplacementHandle);
		ReplacementRemaining = SystemLibrary::GetTimerRemainingTimeHandle(ReplacementHandle);
	}

	// Observe that an untouched actor holds the empty defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (CallbackCount != 0)
		{
			return false;
		}
		if (bFirstHandleActiveBeforeReplace != false)
		{
			return false;
		}
		if (bFirstHandleInactiveAfterReplace != false)
		{
			return false;
		}
		if (bReplacementHandleActive != false)
		{
			return false;
		}
		return ReplacementRemaining == 0.0f;
	}

	// Observe that calling the shared callback directly increments the count.
	UFUNCTION()
	bool DirectCallback()
	{
		SharedCallback();
		return CallbackCount == 1;
	}
}
/** @end */

/**
 * @begin timer-ui-countdown-and-ai-state-patterns
 * @summary UI countdown and AI-state timer patterns on one actor. C++ compiles then verifies the setup flags by path, so those UPROPERTY names are part of the contract and are kept verbatim. CSV NegativeDiagnostic is a heuristic.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerUiCountdownAiStateActor : AActor
{
	UPROPERTY()
	int CountdownValue = 0;

	UPROPERTY()
	bool bPromptVisible = false;

	UPROPERTY()
	bool bPromptHiddenByTimer = false;

	UPROPERTY()
	bool bCanAttack = false;

	UPROPERTY()
	bool bAlertState = false;

	UPROPERTY()
	bool bCountdownTimerCleared = false;

	UPROPERTY()
	bool bPromptTimerActiveAfterSetup = false;

	UPROPERTY()
	bool bCountdownTimerActiveAfterSetup = false;

	UPROPERTY()
	bool bAttackGateTimerActiveAfterSetup = false;

	UPROPERTY()
	bool bAlertStateTimerActiveAfterSetup = false;

	FTimerHandle PromptHandle;
	FTimerHandle CountdownHandle;
	FTimerHandle AttackGateHandle;
	FTimerHandle AlertStateHandle;

	// Hide the prompt when its timer fires.
	UFUNCTION()
	void HidePrompt()
	{
		bPromptVisible = false;
		bPromptHiddenByTimer = true;
	}

	// Decrement the countdown and clear the looping timer at zero.
	UFUNCTION()
	void AdvanceCountdown()
	{
		CountdownValue -= 1;
		if (CountdownValue <= 0)
		{
			CountdownValue = 0;
			System::ClearAndInvalidateTimerHandle(CountdownHandle);
			bCountdownTimerCleared = !SystemLibrary::TimerExistsHandle(CountdownHandle);
		}
	}

	// Unlock attacking when the gate timer fires.
	UFUNCTION()
	void UnlockAttack()
	{
		bCanAttack = true;
	}

	// Enter the alert state when its timer fires.
	UFUNCTION()
	void EnterAlertState()
	{
		bAlertState = true;
	}

	// WorldStory: BeginPlay arms the four UI/AI timers and records whether each is active.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bPromptVisible = true;
		CountdownValue = 3;
		bCanAttack = false;
		bAlertState = false;

		PromptHandle = System::SetTimer(this, n"HidePrompt", 0.1f, false);
		CountdownHandle = System::SetTimer(this, n"AdvanceCountdown", 0.1f, true);
		AttackGateHandle = System::SetTimer(this, n"UnlockAttack", 0.1f, false);
		AlertStateHandle = System::SetTimer(this, n"EnterAlertState", 0.2f, false);

		bPromptTimerActiveAfterSetup = SystemLibrary::IsTimerActiveHandle(PromptHandle);
		bCountdownTimerActiveAfterSetup = SystemLibrary::IsTimerActiveHandle(CountdownHandle);
		bAttackGateTimerActiveAfterSetup = SystemLibrary::IsTimerActiveHandle(AttackGateHandle);
		bAlertStateTimerActiveAfterSetup = SystemLibrary::IsTimerActiveHandle(AlertStateHandle);
	}

	// Observe that an untouched actor holds the empty UI/AI defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (CountdownValue != 0)
		{
			return false;
		}
		if (bPromptVisible != false)
		{
			return false;
		}
		if (bPromptHiddenByTimer != false)
		{
			return false;
		}
		if (bCanAttack != false)
		{
			return false;
		}
		if (bAlertState != false)
		{
			return false;
		}
		if (bCountdownTimerCleared != false)
		{
			return false;
		}
		if (bPromptTimerActiveAfterSetup != false)
		{
			return false;
		}
		if (bCountdownTimerActiveAfterSetup != false)
		{
			return false;
		}
		if (bAttackGateTimerActiveAfterSetup != false)
		{
			return false;
		}
		return bAlertStateTimerActiveAfterSetup == false;
	}

	// Observe that HidePrompt, UnlockAttack and EnterAlertState mutate state without spawning.
	UFUNCTION()
	bool HidePromptAndUnlock()
	{
		bPromptVisible = true;
		HidePrompt();
		UnlockAttack();
		EnterAlertState();

		if (bPromptVisible != false)
		{
			return false;
		}
		if (bPromptHiddenByTimer != true)
		{
			return false;
		}
		if (bCanAttack != true)
		{
			return false;
		}
		return bAlertState == true;
	}

	// Observe that AdvanceCountdown clamps at zero.
	UFUNCTION()
	bool AdvanceCountdownClampsZero()
	{
		CountdownValue = 1;
		AdvanceCountdown();
		return CountdownValue == 0;
	}
}
/** @end */

/**
 * @begin timer-use-case-buff-duration
 * @summary A buff-duration SetTimer pattern: ApplySpeedBuff arms a timer that later restores defaults. C++ verifies bHasSpeedBuff after BeginPlay ApplySpeedBuff(10), so those UPROPERTY names are part of the contract and are kept.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerBuffDurationActor : AActor
{
	UPROPERTY()
	bool bHasSpeedBuff = false;

	UPROPERTY()
	float BuffRemainingTime = 0.0f;

	UPROPERTY()
	float SpeedMultiplier = 1.0f;

	FTimerHandle BuffHandle;

	// Apply a speed buff and arm a timer to remove it after Duration.
	UFUNCTION()
	void ApplySpeedBuff(float Duration)
	{
		Print("Applying speed buff for " + Duration + " seconds");
		bHasSpeedBuff = true;
		SpeedMultiplier = 2.0f;

		BuffHandle = System::SetTimer(this, n"RemoveSpeedBuff", Duration, false);
		BuffRemainingTime = SystemLibrary::GetTimerRemainingTimeHandle(BuffHandle);

		Print("Speed buff active, remaining: " + BuffRemainingTime + " seconds");
	}

	// Restore the default speed when the buff timer fires.
	UFUNCTION()
	void RemoveSpeedBuff()
	{
		Print("Speed buff expired");
		bHasSpeedBuff = false;
		SpeedMultiplier = 1.0f;
		BuffRemainingTime = 0.0f;
	}

	// WorldStory: BeginPlay applies a ten-second speed buff.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerUseCaseBuffDuration: Buff duration management");
		ApplySpeedBuff(10.0f);  // 10 second buff
	}

	// Observe that an untouched actor holds the empty buff defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bHasSpeedBuff != false)
		{
			return false;
		}
		if (BuffRemainingTime != 0.0f)
		{
			return false;
		}
		return SpeedMultiplier == 1.0f;
	}

	// Observe that RemoveSpeedBuff restores the default speed fields.
	UFUNCTION()
	bool RemoveRestoresDefaults()
	{
		bHasSpeedBuff = true;
		SpeedMultiplier = 2.0f;
		BuffRemainingTime = 10.0f;
		RemoveSpeedBuff();

		if (bHasSpeedBuff != false)
		{
			return false;
		}
		if (SpeedMultiplier != 1.0f)
		{
			return false;
		}
		return BuffRemainingTime == 0.0f;
	}
}
/** @end */

/**
 * @begin timer-use-case-periodic-check
 * @summary A periodic health-check SetTimer pattern. C++ compiles then verifies bHealthCheckActive after BeginPlay, so those UPROPERTY names are part of the contract and are kept verbatim. CSV NegativeDiagnostic is a heuristic.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerPeriodicCheckActor : AActor
{
	UPROPERTY()
	int CheckCount = 0;

	UPROPERTY()
	float CurrentHealth = 100.0f;

	UPROPERTY()
	bool bHealthCheckActive = false;

	FTimerHandle HealthCheckHandle;

	// Run one health check and stop the timer when health is depleted.
	UFUNCTION()
	void CheckHealth()
	{
		CheckCount++;
		Print("Health check #" + CheckCount + ", current health: " + CurrentHealth);

		if (CurrentHealth <= 0.0f)
		{
			Print("Health depleted, stopping health check");
			System::ClearAndInvalidateTimerHandle(HealthCheckHandle);
			bHealthCheckActive = false;
		}
	}

	// WorldStory: BeginPlay starts a looping health-check timer.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerUseCasePeriodicCheck: Periodic health monitoring");

		HealthCheckHandle = System::SetTimer(this, n"CheckHealth", 1.0f, true);
		bHealthCheckActive = SystemLibrary::IsTimerActiveHandle(HealthCheckHandle);

		Print("Health check timer started (1.0s interval)");
	}

	// Observe that an untouched actor holds the empty health-check defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (CheckCount != 0)
		{
			return false;
		}
		if (CurrentHealth != 100.0f)
		{
			return false;
		}
		return bHealthCheckActive == false;
	}

	// Observe that CheckHealth at zero health stops the looping timer.
	UFUNCTION()
	bool ZeroHealthStops()
	{
		CurrentHealth = 0.0f;
		bHealthCheckActive = true;
		CheckHealth();

		if (CheckCount != 1)
		{
			return false;
		}
		if (CurrentHealth != 0.0f)
		{
			return false;
		}
		return bHealthCheckActive == false;
	}
}
/** @end */

/**
 * @begin timer-use-case-skill-cooldown
 * @summary A skill-cooldown SetTimer pattern: UseSkill arms a cooldown timer and a second use while cooling is a no-op. C++ verifies bSkillOnCooldown and SkillUseCount after BeginPlay, so those UPROPERTY names are part of the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageTimerSkillCooldownActor : AActor
{
	UPROPERTY()
	bool bSkillOnCooldown = false;

	UPROPERTY()
	float CooldownRemaining = 0.0f;

	UPROPERTY()
	int SkillUseCount = 0;

	FTimerHandle CooldownHandle;

	// Use the skill, or no-op when the cooldown is already armed.
	UFUNCTION()
	void UseSkill()
	{
		if (bSkillOnCooldown)
		{
			Print("Skill is on cooldown, remaining: " + CooldownRemaining);
			return;
		}

		SkillUseCount++;
		Print("Skill used! Count: " + SkillUseCount);

		bSkillOnCooldown = true;
		CooldownHandle = System::SetTimer(this, n"OnCooldownComplete", 3.0f, false);
		CooldownRemaining = SystemLibrary::GetTimerRemainingTimeHandle(CooldownHandle);
		Print("Cooldown started, " + CooldownRemaining + " seconds remaining");
	}

	// Clear the cooldown when the timer fires.
	UFUNCTION()
	void OnCooldownComplete()
	{
		bSkillOnCooldown = false;
		Print("Cooldown complete, skill ready!");
	}

	// WorldStory: BeginPlay uses the skill once so the cooldown is armed.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("TimerUseCaseSkillCooldown: Simulating skill cooldown pattern");
		UseSkill();  // First use should succeed
	}

	// Observe that an untouched actor holds the empty cooldown defaults.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (bSkillOnCooldown != false)
		{
			return false;
		}
		if (CooldownRemaining != 0.0f)
		{
			return false;
		}
		return SkillUseCount == 0;
	}

	// Observe that UseSkill is a no-op while the cooldown is already armed.
	UFUNCTION()
	bool BlockedWhileCooling()
	{
		bSkillOnCooldown = true;
		UseSkill();

		if (SkillUseCount != 0)
		{
			return false;
		}
		return bSkillOnCooldown == true;
	}

	// Observe that OnCooldownComplete clears the cooldown flag.
	UFUNCTION()
	bool OnCooldownCompleteClears()
	{
		bSkillOnCooldown = true;
		OnCooldownComplete();
		return bSkillOnCooldown == false;
	}
}
/** @end */
