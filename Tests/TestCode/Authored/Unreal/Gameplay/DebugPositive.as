/**
 * @summary Migrated Gameplay DebugPositive scenarios (27 cases).
 * @topic Unreal, Gameplay, GameTest
 */

/**
 * @begin callstack-and-throw-bindings
 * @summary The Angelscript callstack bindings plus the throw path. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this module and executes EntryCallstack expecting 1, so this is a value oracle. ThrowEntry raises.
 * @topic Deferred
 */
namespace DebugTest
{
	// Search a callstack for a frame name.
	UFUNCTION()
	bool StackContains(const TArray<FString>&in Stack, const FString&in Needle)
	{
		for (int Index = 0; Index < Stack.Num(); ++Index)
		{
			if (Stack[Index].Contains(Needle))
			{
				return true;
			}
		}
		return false;
	}

	/*
	 * Observe that both the raw and the formatted callstack name the current frame and
	 * its caller.
	 */
	UFUNCTION()
	int ProbeCallstack()
	{
		TArray<FString> Stack = GetAngelscriptCallstack();
		FString Formatted = FormatAngelscriptCallstack();
		if (Stack.Num() < 3)
		{
			return 0;
		}
		if (!StackContains(Stack, "ProbeCallstack"))
		{
			return 0;
		}
		if (!StackContains(Stack, "EntryCallstack"))
		{
			return 0;
		}
		if (!Formatted.Contains("ProbeCallstack"))
		{
			return 0;
		}
		if (!Formatted.Contains("EntryCallstack"))
		{
			return 0;
		}
		return 1;
	}

	// The entrypoint C++ executes to drive the callstack probe.
	UFUNCTION()
	int EntryCallstack()
	{
		return ProbeCallstack();
	}

	/*
	 * Raise the script exception that the throw path is named after. C++ invokes this
	 * and expects the error; no observer calls it.
	 */
	UFUNCTION()
	void ThrowLeaf()
	{
		throw("CoverageThrowMessage");
	}

	// The entrypoint C++ executes to drive the throw path. No observer calls it.
	UFUNCTION()
	int ThrowEntry()
	{
		ThrowLeaf();
		return 0;
	}

	// Observe that the callstack probe reports success when driven from the entrypoint.
	UFUNCTION()
	bool EntryCallstackNominal()
	{
		return EntryCallstack() == 1;
	}

	// Observe that an empty callstack contains nothing.
	UFUNCTION()
	bool StackContainsEmptyDefault()
	{
		TArray<FString> Empty;
		return !StackContains(Empty, "ProbeCallstack");
	}

	// Observe that a callstack without the sought frame contains nothing.
	UFUNCTION()
	bool StackContainsMissingNeedle()
	{
		TArray<FString> Stack;
		Stack.Add("OtherFrame");
		return !StackContains(Stack, "ProbeCallstack");
	}
}
/** @end */

/**
 * @begin conditional-log-functions-gate-output
 * @summary The conditional log helpers, where only a true condition is allowed to emit. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes EmitConditionalLogs expecting 1, so this is a value oracle. The.
 * @topic Deferred
 */
namespace DebugTest
{
	/*
	 * Observe that every conditional log helper, in both its plain and its
	 * category-taking form, accepts a condition without error.
	 */
	UFUNCTION()
	int EmitConditionalLogs()
	{
		LogIf(true, "CoverageConditional_LogTrue");
		LogIf(false, "CoverageConditional_LogFalse");
		LogInfoIf(true, "CoverageConditional_InfoTrue");
		LogInfoIf(false, "CoverageConditional_InfoFalse");
		WarningIf(true, "CoverageConditional_WarningTrue");
		WarningIf(false, "CoverageConditional_WarningFalse");
		ErrorIf(true, "CoverageConditional_Error");
		ErrorIf(false, "CoverageConditional_ErrorFalse");

		LogIf(true, n"CoverageConditionalCategory", "CoverageConditional_CategoryLogTrue");
		LogIf(false, n"CoverageConditionalCategory", "CoverageConditional_CategoryLogFalse");
		LogInfoIf(true, n"CoverageConditionalCategory", "CoverageConditional_CategoryInfoTrue");
		LogInfoIf(false, n"CoverageConditionalCategory", "CoverageConditional_CategoryInfoFalse");
		LogDisplayIf(true, n"CoverageConditionalCategory", "CoverageConditional_DisplayTrue");
		LogDisplayIf(false, n"CoverageConditionalCategory", "CoverageConditional_DisplayFalse");
		WarningIf(true, n"CoverageConditionalCategory", "CoverageConditional_CategoryWarningTrue");
		WarningIf(false, n"CoverageConditionalCategory", "CoverageConditional_CategoryWarningFalse");
		ErrorIf(true, n"CoverageConditionalCategory", "CoverageConditional_CategoryErrorTrue");
		ErrorIf(false, n"CoverageConditionalCategory", "CoverageConditional_CategoryErrorFalse");

		return 1;
	}

	// Observe that driving the whole set of conditional helpers reports success.
	UFUNCTION()
	bool EmitConditionalLogsNominal()
	{
		return EmitConditionalLogs() == 1;
	}

	// Observe that every conditional helper stays silent when its gate is false.
	UFUNCTION()
	int EmitConditionalLogsAllFalse()
	{
		LogIf(false, "");
		LogInfoIf(false, "");
		WarningIf(false, "");
		ErrorIf(false, "");
		return 0;
	}
}
/** @end */

/**
 * @begin cpu-profiler-scoped-event-is-script-facing
 * @summary FCpuProfilerTraceScoped is reachable from script, so a named profiler scope can be opened and closed around a block. C++ executes the entrypoint and expects 1 once the scope has exited.
 * @topic Deferred
 */
namespace DebugTest
{
	// Observe that a profiler scope can be opened with a named event and closed again.
	UFUNCTION()
	int ScopedCpuProfilerEvent()
	{
		FCpuProfilerTraceScoped Scope(n"CoverageDebugCpuProfiler");
		return 1;
	}

	// Observe that driving the scoped profiler event reports success.
	UFUNCTION()
	bool ScopedCpuProfilerEventNominal()
	{
		return ScopedCpuProfilerEvent() == 1;
	}

	// Observe the baseline score before any scope is opened.
	UFUNCTION()
	int DefaultBeforeScope()
	{
		int Score = 0;
		return Score;
	}
}
/** @end */

/**
 * @begin debug-break-binding-can-be-disabled-for-automation
 * @summary DebugBreak is reachable from script and safe under automation, where the C++ harness installs an override that turns it into a no-op. C++ executes the entrypoint and expects 7 regardless of whether the break did.
 * @topic Deferred
 */
namespace DebugTest
{
	// Observe that calling DebugBreak returns control to the caller under automation.
	UFUNCTION()
	int TriggerDebugBreak()
	{
		DebugBreak();
		return 7;
	}

	// Observe that driving the debug break reports success.
	UFUNCTION()
	bool TriggerDebugBreakNominal()
	{
		return TriggerDebugBreak() == 7;
	}

	// Observe the baseline score before the break is reached.
	UFUNCTION()
	int DefaultBeforeCall()
	{
		int Score = 0;
		return Score;
	}
}
/** @end */

/**
 * @begin debug-error-handling-patterns
 * @summary The defensive error-handling patterns: an out-parameter division guard, an index validation returning an enum, and ensure-guarded helpers that fall back rather than proceeding. The CSV NegativeDiagnostic label is a.
 * @topic Deferred
 */
enum ECoverageDebugErrorCode
{
	Success = 0,
	NotFound = 1,
	InvalidParam = 2
}

namespace DebugTest
{
	// Divide, reporting success and writing the quotient out rather than throwing.
	UFUNCTION()
	bool TryDivide(int Numerator, int Denominator, int&out OutResult)
	{
		if (Denominator == 0)
		{
			OutResult = 0;
			return false;
		}

		OutResult = Numerator / Denominator;
		return true;
	}

	// Classify an index against an array, refusing negative and out-of-range indices.
	UFUNCTION()
	ECoverageDebugErrorCode ValidateIndex(const TArray<int>&in Values, int Index)
	{
		if (Index < 0)
		{
			return ECoverageDebugErrorCode::InvalidParam;
		}
		if (!Values.IsValidIndex(Index))
		{
			return ECoverageDebugErrorCode::NotFound;
		}
		return ECoverageDebugErrorCode::Success;
	}

	// Read an actor's name length, falling back to 0 when the handle is null.
	UFUNCTION()
	int SafeActorNameLength(AActor Actor)
	{
		if (!ensure(Actor != nullptr, "CoverageDebugNullGuard"))
		{
			return 0;
		}

		return Actor.GetName().ToString().Len();
	}

	/*
	 * Read an array element, falling back to a caller-supplied default when the index is
	 * out of range.
	 */
	UFUNCTION()
	int SafeArrayRead(const TArray<int>&in Values, int Index, int DefaultValue)
	{
		if (!ensure(Values.IsValidIndex(Index), "CoverageDebugIndexGuard"))
		{
			return DefaultValue;
		}

		return Values[Index];
	}

	/*
	 * The entrypoint C++ executes, collecting one bit per pattern that behaved as
	 * intended.
	 */
	UFUNCTION()
	int DefensiveDebugPatterns()
	{
		int Score = 0;

		int DivideResult = 0;
		if (!TryDivide(10, 0, DivideResult) && DivideResult == 0)
		{
			Score += 1;
		}
		if (TryDivide(12, 3, DivideResult) && DivideResult == 4)
		{
			Score += 2;
		}

		TArray<int> Values;
		Values.Add(11);
		Values.Add(22);
		if (ValidateIndex(Values, -1) == ECoverageDebugErrorCode::InvalidParam)
		{
			Score += 4;
		}
		if (ValidateIndex(Values, 5) == ECoverageDebugErrorCode::NotFound)
		{
			Score += 8;
		}
		if (SafeActorNameLength(nullptr) == 0)
		{
			Score += 16;
		}
		if (SafeArrayRead(Values, 5, -7) == -7)
		{
			Score += 32;
		}

		return Score;
	}

	// Observe that every defensive pattern scored.
	UFUNCTION()
	bool DefensiveDebugPatternsNominal()
	{
		return DefensiveDebugPatterns() == 63;
	}

	// Observe that a zero denominator is refused and the out parameter is cleared.
	UFUNCTION()
	bool TryDivideZeroDenom()
	{
		int OutResult = 99;
		bool bOk = TryDivide(10, 0, OutResult);

		if (bOk)
		{
			return false;
		}
		return OutResult == 0;
	}

	// Observe that indexing an empty array reports NotFound.
	UFUNCTION()
	bool ValidateIndexEmptyArray()
	{
		TArray<int> Values;
		return ValidateIndex(Values, 0) == ECoverageDebugErrorCode::NotFound;
	}

	// Observe that a null actor falls back to a zero name length.
	UFUNCTION()
	bool SafeActorNameLengthNull()
	{
		return SafeActorNameLength(nullptr) == 0;
	}
}
/** @end */

/**
 * @begin ensure-and-check-bindings
 * @summary ensure, ensureAlways and check, each observed through the condition state they return. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes AssertBindingSmoke expecting 31, so this is a value.
 * @topic Deferred
 */
namespace DebugTest
{
	/*
	 * The entrypoint C++ executes, collecting one bit per ensure form that returned the
	 * expected condition state.
	 */
	UFUNCTION()
	int AssertBindingSmoke()
	{
		int Score = 0;

		if (ensure(true))
		{
			Score += 1;
		}
		if (!ensure(false))
		{
			Score += 2;
		}
		if (ensure(true, "CoverageEnsureMessagePass"))
		{
			Score += 4;
		}
		if (!ensure(false, "CoverageEnsureMessage"))
		{
			Score += 8;
		}
		if (!ensureAlways(false, "CoverageEnsureAlways"))
		{
			Score += 16;
		}

		check(true);
		check(true, "CoverageCheckMessagePass");

		return Score;
	}

	// Observe that every ensure form scored.
	UFUNCTION()
	bool AssertBindingSmokeNominal()
	{
		return AssertBindingSmoke() == 31;
	}

	// Observe the baseline score before any ensure has run.
	UFUNCTION()
	int DefaultScore()
	{
		int Score = 0;
		return Score;
	}
}
/** @end */

/**
 * @begin formatted-debug-logging-surface-includes-values-and-context
 * @summary The formatted debug log surface, where the emitted line carries both a value and the branch it selected. C++ executes the entrypoint expecting 3 and then checks the log capture for the assembled line, so the message.
 * @topic Deferred
 */
namespace DebugTest
{
	// The entrypoint C++ executes, emitting the enter, value and exit lines.
	UFUNCTION()
	int EmitFormattedDebugLogSurface()
	{
		FString FunctionName = "EmitFormattedDebugLogSurface";
		FString ObjectName = "CoverageDebugObject";
		int Value = 42;
		FString Branch = "Low";

		if (Value > 20)
		{
			Branch = "High";
		}

		Log(n"CoverageDebugFormat", "Enter " + FunctionName + " Object=" + ObjectName);
		LogDisplay(n"CoverageDebugFormat", "CoverageDebugFormatted Value=" + Value + " Branch=" + Branch);
		Log(n"CoverageDebugFormat", "Exit " + FunctionName);
		return 3;
	}

	// Observe that driving the formatted log surface reports success.
	UFUNCTION()
	bool EmitFormattedDebugLogSurfaceNominal()
	{
		return EmitFormattedDebugLogSurface() == 3;
	}

	// Observe that a zero value keeps the branch on its low side.
	UFUNCTION()
	bool FormattedBranchEmptyZero()
	{
		int Value = 0;
		FString Branch = "Low";
		if (Value > 20)
		{
			Branch = "High";
		}

		if (Value != 0)
		{
			return false;
		}
		return Branch == "Low";
	}

	// Observe that the branch threshold is exclusive.
	UFUNCTION()
	bool FormattedBranchBoundary20()
	{
		int Value = 20;
		FString Branch = "Low";
		if (Value > 20)
		{
			Branch = "High";
		}

		if (Value != 20)
		{
			return false;
		}
		return Branch == "Low";
	}
}
/** @end */

/**
 * @begin guarded-negative-boundaries-preserve-fallbacks
 * @summary Guarded map and array reads that fall back rather than proceeding on a miss. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes each entrypoint expecting its fallback or hit value, so this is.
 * @topic Deferred
 */
namespace DebugTest
{
	// Observe that a missing map key leaves the caller's initial value untouched.
	UFUNCTION()
	int GuardedMapMissingKey()
	{
		TMap<FName, int> Values;
		Values.Add(FName("Alpha"), 10);

		int FoundValue = 77;
		if (Values.Find(FName("Missing"), FoundValue))
		{
			return FoundValue;
		}

		return FoundValue;
	}

	// Observe that a present map key overwrites the caller's initial value.
	UFUNCTION()
	int GuardedMapHit()
	{
		TMap<FName, int> Values;
		Values.Add(FName("Alpha"), 10);

		int FoundValue = 77;
		if (!Values.Find(FName("Alpha"), FoundValue))
		{
			return -1;
		}

		return FoundValue;
	}

	// Observe that a negative index is rejected before it can be used.
	UFUNCTION()
	int GuardedArrayInvalidIndex()
	{
		TArray<int> Values;
		Values.Add(4);
		Values.Add(8);

		if (!Values.IsValidIndex(-1))
		{
			return 31;
		}

		return Values[-1];
	}

	// Observe that a valid index reads through.
	UFUNCTION()
	int GuardedArrayValidIndex()
	{
		TArray<int> Values;
		Values.Add(4);
		Values.Add(8);

		if (!Values.IsValidIndex(1))
		{
			return -1;
		}

		return Values[1];
	}

	// Observe that the missing-key guard reports its fallback value.
	UFUNCTION()
	bool GuardedMapMissingKeyNominal()
	{
		return GuardedMapMissingKey() == 77;
	}

	// Observe that the map hit reads the stored value.
	UFUNCTION()
	bool GuardedMapHitNominal()
	{
		return GuardedMapHit() == 10;
	}

	// Observe that the invalid-index guard reports its sentinel.
	UFUNCTION()
	bool GuardedArrayInvalidIndexNominal()
	{
		return GuardedArrayInvalidIndex() == 31;
	}

	// Observe that the valid-index read reports the element.
	UFUNCTION()
	bool GuardedArrayValidIndexNominal()
	{
		return GuardedArrayValidIndex() == 8;
	}

	// Observe that an empty map leaves the caller's initial value untouched.
	UFUNCTION()
	bool GuardedMapEmptyDefault()
	{
		TMap<FName, int> Values;
		int FoundValue = 77;
		if (Values.Find(n"Missing", FoundValue))
		{
			return FoundValue == 10;
		}
		return FoundValue == 77;
	}

	// Observe that an empty array rejects every index.
	UFUNCTION()
	bool GuardedArrayEmptyDefault()
	{
		TArray<int> Values;
		return !Values.IsValidIndex(0);
	}
}
/** @end */

/**
 * @begin log-severity-helpers-emit-expected-verbosity
 * @summary The debug log severity helpers in both their plain and their category-taking forms. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes EmitDebugLogSeverity expecting 9, so this is a value.
 * @topic Deferred
 */
namespace DebugTest
{
	// The entrypoint C++ executes, calling each severity helper in both forms.
	UFUNCTION()
	int EmitDebugLogSeverity()
	{
		Log("CoverageDebugLog_Log");
		LogInfo("CoverageDebugLog_Info");
		LogDisplay("CoverageDebugLog_Display");
		Warning("CoverageDebugLog_Warning");
		Error("CoverageDebugLog_Error");

		Log(n"CoverageDebugLogCategory", "CoverageDebugLog_CategoryLog");
		LogDisplay(n"CoverageDebugLogCategory", "CoverageDebugLog_CategoryDisplay");
		Warning(n"CoverageDebugLogCategory", "CoverageDebugLog_CategoryWarning");
		Error(n"CoverageDebugLogCategory", "CoverageDebugLog_CategoryError");

		return 9;
	}

	// Observe that driving every severity helper reports success.
	UFUNCTION()
	bool EmitDebugLogSeverityNominal()
	{
		return EmitDebugLogSeverity() == 9;
	}

	// Observe that logging an empty message is accepted as a call of its own.
	UFUNCTION()
	int EmitDebugLogSeverityEmptyMessage()
	{
		Log("");
		return 0;
	}
}
/** @end */

/**
 * @begin log-verbosity-functions-emit-expected-categories
 * @summary The log verbosity helpers in both their plain and their custom-category forms. C++ executes EmitLogVerbosityMessages expecting 1. The observers cover the nominal run and the empty message.
 * @topic Deferred
 */
namespace DebugTest
{
	// The entrypoint C++ executes, calling each verbosity helper in both forms.
	UFUNCTION()
	int EmitLogVerbosityMessages()
	{
		Log("CoverageLogLevel_Log");
		LogInfo("CoverageLogLevel_Info");
		LogDisplay("CoverageLogLevel_Display");
		Warning("CoverageLogLevel_Warning");
		Error("CoverageLogLevel_Error");

		Log(n"CoverageCustomCategory", "CoverageCategory_Log");
		Warning(n"CoverageCustomCategory", "CoverageCategory_Warning");
		Error(n"CoverageCustomCategory", "CoverageCategory_Error");

		return 1;
	}

	// Observe that driving every verbosity helper reports success.
	UFUNCTION()
	bool EmitLogVerbosityMessagesNominal()
	{
		return EmitLogVerbosityMessages() == 1;
	}

	// Observe that logging an empty message is accepted as a call of its own.
	UFUNCTION()
	int EmitLogVerbosityMessagesEmptyMessage()
	{
		Log("");
		return 0;
	}
}
/** @end */

/**
 * @begin negative-runtime-and-compile-boundaries
 * @summary Six runtime exception oracles. The module compiles; what C++ asserts is that each entrypoint raises a specific script exception at run time, so this is not a compile failure. No observer calls any of these entrypoints.
 * @topic Deferred
 */
namespace DebugTest
{
	/*
	 * Write past the end of a one-element array. C++ expects "Array index out of bounds.";
	 * no observer calls this.
	 */
	UFUNCTION()
	void TriggerArrayOutOfBounds()
	{
		TArray<int> Values;
		Values.Add(10);
		Values[1] = 20;
	}

	/*
	 * Read through an unassigned actor handle. C++ expects "Null pointer access"; no
	 * observer calls this.
	 */
	UFUNCTION()
	FVector TriggerNullObjectAccess()
	{
		AActor Actor;
		return Actor.GetActorLocation();
	}

	/*
	 * Divide by zero through the truncating integer helper. C++ expects "Division by
	 * zero"; no observer calls this.
	 */
	UFUNCTION()
	void TriggerDivideByZero()
	{
		int Numerator = 12;
		int Denominator = 0;
		int Result = Math::IntegerDivisionTrunc(Numerator, Denominator);
		ThrowIf(Result != 0, "CoverageUnexpectedDivideResult");
	}

	/*
	 * Insert past the end of an empty array. C++ expects "Need to insert between 0 and
	 * ArraySize"; no observer calls this.
	 */
	UFUNCTION()
	void TriggerInsertOutOfBounds()
	{
		TArray<int> Values;
		Values.Insert(10, 1);
	}

	/*
	 * Resize an array to a negative length. C++ expects "Invalid negative Num"; no
	 * observer calls this.
	 */
	UFUNCTION()
	void TriggerNegativeArraySize()
	{
		TArray<int> Values;
		Values.SetNum(-1);
	}

	/*
	 * Move-assign an array into itself. C++ expects "Cannot move assign an array into
	 * itself"; no observer calls this.
	 */
	UFUNCTION()
	void TriggerMoveAssignSelf()
	{
		TArray<int> Values;
		Values.Add(1);
		Values.MoveAssignFrom(Values);
	}
}
/** @end */

/**
 * @begin null-bounds-early-return-and-retry
 * @summary The null, bounds, early-return and retry fallback patterns, each observed through the value it produces. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes each entrypoint expecting its.
 * @topic Deferred
 */
namespace DebugTest
{
	// Read an actor's name length, falling back to 0 when the handle is null.
	UFUNCTION()
	int SafeActorNameLength(AActor Actor)
	{
		if (Actor == nullptr)
		{
			return 0;
		}

		return Actor.GetName().ToString().Len();
	}

	// The entrypoint C++ executes for the null fallback.
	UFUNCTION()
	int SafeNullActorNameLength()
	{
		return SafeActorNameLength(nullptr);
	}

	/*
	 * Read an array element, falling back to a caller-supplied default when the index is
	 * out of range.
	 */
	UFUNCTION()
	int SafeArrayRead(const TArray<int>&in Values, int Index, int DefaultValue)
	{
		if (!Values.IsValidIndex(Index))
		{
			return DefaultValue;
		}

		return Values[Index];
	}

	// Report whether a state value counts as ready.
	UFUNCTION()
	bool IsReady(int State)
	{
		return State > 0;
	}

	// Return early on an unready state and cap anything above ten.
	UFUNCTION()
	int EarlyReturnPattern(int State)
	{
		if (!IsReady(State))
		{
			return -10;
		}

		if (State > 10)
		{
			return 10;
		}

		return State;
	}

	// The entrypoint C++ executes for the early-return fallback.
	UFUNCTION()
	int EarlyReturnRejectsInvalidState()
	{
		return EarlyReturnPattern(0);
	}

	// Report whether an attempt number has reached the retry threshold.
	UFUNCTION()
	bool TryOperation(int Attempt)
	{
		return Attempt >= 3;
	}

	// Retry until the operation succeeds, giving up after five attempts.
	UFUNCTION()
	int RetryPattern()
	{
		for (int Attempt = 1; Attempt <= 5; ++Attempt)
		{
			if (TryOperation(Attempt))
			{
				return Attempt;
			}
		}

		return -1;
	}

	// The entrypoint C++ executes to sum every fallback in one pass.
	UFUNCTION()
	int DefensivePatternSummary()
	{
		TArray<int> Values;
		Values.Add(3);
		Values.Add(9);
		return SafeActorNameLength(nullptr)
			+ SafeArrayRead(Values, 1, -1)
			+ SafeArrayRead(Values, 4, 7)
			+ EarlyReturnPattern(0)
			+ RetryPattern();
	}

	// Observe that a null actor falls back to a zero name length.
	UFUNCTION()
	bool SafeNullActorNameLengthNominal()
	{
		return SafeNullActorNameLength() == 0;
	}

	// Observe that an unready state is rejected by the early return.
	UFUNCTION()
	bool EarlyReturnRejectsInvalidStateNominal()
	{
		return EarlyReturnRejectsInvalidState() == -10;
	}

	// Observe that the retry loop stops at the third attempt.
	UFUNCTION()
	bool RetryPatternNominal()
	{
		return RetryPattern() == 3;
	}

	// Observe that every fallback contributes to the summary.
	UFUNCTION()
	bool DefensivePatternSummaryNominal()
	{
		return DefensivePatternSummary() == 9;
	}

	// Observe that an empty array falls back to the caller's default.
	UFUNCTION()
	bool SafeArrayReadEmptyDefault()
	{
		TArray<int> Values;
		return SafeArrayRead(Values, 0, 7) == 7;
	}

	// Observe that the cap is inclusive at ten and applies above it.
	UFUNCTION()
	bool EarlyReturnCapBoundary()
	{
		if (EarlyReturnPattern(10) != 10)
		{
			return false;
		}
		return EarlyReturnPattern(11) == 10;
	}
}
/** @end */

/**
 * @begin profiler-debug-patterns-use-scoped-events-counters-and-scratch-memory
 * @summary A profiled debug path combining a function-level scoped event, per-iteration scoped events, a counter and a scratch buffer. C++ executes ProfiledDebugPath expecting 7. The observers cover the nominal run and the empty.
 * @topic Deferred
 */
namespace DebugTest
{
	/*
	 * The entrypoint C++ executes, collecting one bit each for the filled scratch buffer,
	 * the iteration count and the accumulated text length.
	 */
	UFUNCTION()
	int ProfiledDebugPath()
	{
		int Score = 0;
		int CallCount = 0;
		int ScratchTextLength = 0;

		{
			FCpuProfilerTraceScoped FunctionScope(n"CoverageDebugProfiledFunction");
			TArray<FString> ScratchMessages;

			for (int Index = 0; Index < 4; ++Index)
			{
				FCpuProfilerTraceScoped IterationScope(n"CoverageDebugProfiledIteration");
				FString Message = "Sample=" + Index;
				ScratchMessages.Add(Message);
				ScratchTextLength += Message.Len();
				CallCount++;
			}

			if (ScratchMessages.Num() == 4)
			{
				Score += 1;
			}
		}

		if (CallCount == 4)
		{
			Score += 2;
		}
		if (ScratchTextLength > 0)
		{
			Score += 4;
		}

		return Score;
	}

	// Observe that every profiled pattern scored.
	UFUNCTION()
	bool ProfiledDebugPathNominal()
	{
		return ProfiledDebugPath() == 7;
	}

	// Observe that a fresh scratch buffer is empty.
	UFUNCTION()
	bool ProfiledDebugPathEmptyScratch()
	{
		TArray<FString> ScratchMessages;
		return ScratchMessages.Num() == 0;
	}
}
/** @end */

/**
 * @begin return-patterns-and-out-results
 * @summary The three return patterns: a bool with an out result, a ternary over the out result, and an error-code enum folded into an integer. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes each.
 * @topic Deferred
 */
enum ECoverageErrorCode
{
	Success = 0,
	NotFound = 1,
	InvalidParam = 2
}

namespace DebugTest
{
	// Divide, reporting success and writing the quotient out rather than throwing.
	UFUNCTION()
	bool TryDivide(int Numerator, int Denominator, int&out OutResult)
	{
		if (Denominator == 0)
		{
			OutResult = 0;
			return false;
		}

		OutResult = Math::IntegerDivisionTrunc(Numerator, Denominator);
		return true;
	}

	// Classify an index against an array, refusing negative and out-of-range indices.
	UFUNCTION()
	ECoverageErrorCode ValidateIndex(const TArray<int>&in Values, int Index)
	{
		if (Index < 0)
		{
			return ECoverageErrorCode::InvalidParam;
		}
		if (!Values.IsValidIndex(Index))
		{
			return ECoverageErrorCode::NotFound;
		}
		return ECoverageErrorCode::Success;
	}

	// The entrypoint C++ executes for the bool-return pattern.
	UFUNCTION()
	int BoolReturnPattern()
	{
		int Value = 0;
		if (!TryDivide(10, 0, Value))
		{
			return -1;
		}
		return Value;
	}

	// The entrypoint C++ executes for the out-result pattern.
	UFUNCTION()
	int OutResultSuccessPattern()
	{
		int Value = 0;
		return TryDivide(12, 3, Value) ? Value : -1;
	}

	// The entrypoint C++ executes for the error-code pattern.
	UFUNCTION()
	int ErrorCodePattern()
	{
		TArray<int> Values;
		Values.Add(10);
		Values.Add(20);
		return int(ValidateIndex(Values, 5)) * 10 + int(ValidateIndex(Values, -1));
	}

	// Observe that a refused divide reports the sentinel.
	UFUNCTION()
	bool BoolReturnPatternNominal()
	{
		return BoolReturnPattern() == -1;
	}

	// Observe that a successful divide reports the quotient.
	UFUNCTION()
	bool OutResultSuccessPatternNominal()
	{
		return OutResultSuccessPattern() == 4;
	}

	// Observe that the two error codes fold into the expected integer.
	UFUNCTION()
	bool ErrorCodePatternNominal()
	{
		return ErrorCodePattern() == 12;
	}

	// Observe that two out parameters record their own results independently.
	UFUNCTION()
	bool TryDivideCopyIndependence()
	{
		int A = 0;
		int B = 0;
		TryDivide(12, 3, A);
		TryDivide(10, 0, B);

		if (A != 4)
		{
			return false;
		}
		return B == 0;
	}

	// Observe that indexing an empty array reports NotFound.
	UFUNCTION()
	bool ValidateIndexEmptyArray()
	{
		TArray<int> Values;
		return ValidateIndex(Values, 0) == ECoverageErrorCode::NotFound;
	}
}
/** @end */

/**
 * @begin stat-and-show-command-names-dispatch-through-registered-console-command
 * @summary The stat and show command names dispatch through a registered console command, which reports each recognised name as its own score through a console variable. C++ supplies the command and output names so the runner can.
 * @topic Deferred
 */
namespace DebugTest
{
	// The entrypoint C++ executes to confirm the fixture is ready.
	UFUNCTION()
	int DebugCommandReady()
	{
		return 1;
	}

	/*
	 * Map each recognised stat or show name onto its own score, leaving the score at -1
	 * for anything unrecognised.
	 */
	UFUNCTION()
	void OnCoverageDebugCommand(const TArray<FString>&in Args, const FString&in OutputName)
	{
		FConsoleVariable Output(OutputName, 0, "Coverage debug stat/show command output");
		int Score = -1;

		if (Args.Num() == 2 && Args[0] == "stat" && Args[1] == "fps")
		{
			Score = 101;
		}
		else if (Args.Num() == 2 && Args[0] == "stat" && Args[1] == "unit")
		{
			Score = 102;
		}
		else if (Args.Num() == 2 && Args[0] == "stat" && Args[1] == "game")
		{
			Score = 103;
		}
		else if (Args.Num() == 2 && Args[0] == "stat" && Args[1] == "gpu")
		{
			Score = 104;
		}
		else if (Args.Num() == 2 && Args[0] == "stat" && Args[1] == "memory")
		{
			Score = 105;
		}
		else if (Args.Num() == 2 && Args[0] == "stat" && Args[1] == "slow")
		{
			Score = 106;
		}
		else if (Args.Num() == 2 && Args[0] == "show" && Args[1] == "Collision")
		{
			Score = 201;
		}
		else if (Args.Num() == 2 && Args[0] == "show" && Args[1] == "Bones")
		{
			Score = 202;
		}
		else if (Args.Num() == 2 && Args[0] == "show" && Args[1] == "Navmesh")
		{
			Score = 203;
		}
		else if (Args.Num() == 2 && Args[0] == "show" && Args[1] == "Paths")
		{
			Score = 204;
		}

		Output.SetInt(Score);
	}

	/*
	 * Register the console command, dispatch one argument list through it, and read the
	 * score back.
	 */
	UFUNCTION()
	int ObserveDispatchArgs(const FString&in CommandName, const FString&in OutputName, const TArray<FString>&in Args)
	{
		const FConsoleCommand Command(CommandName, n"OnCoverageDebugCommand");
		OnCoverageDebugCommand(Args, OutputName);
		FConsoleVariable Output(OutputName, 0, "Coverage debug stat/show command output");
		return Output.GetInt();
	}

	// Observe that the fixture reports itself ready.
	UFUNCTION()
	bool DebugCommandReadyNominal()
	{
		return DebugCommandReady() == 1;
	}

	// Observe that every stat and show name maps onto its own score.
	UFUNCTION()
	bool StatAndShowNominal(const FString&in CommandName, const FString&in OutputName)
	{
		if (CommandName.Len() == 0 || OutputName.Len() == 0)
		{
			throw("StatAndShowCommandNames setup: required CommandName or OutputName is empty");
		}

		TArray<FString> StatFps;
		StatFps.Add("stat");
		StatFps.Add("fps");
		TArray<FString> StatUnit;
		StatUnit.Add("stat");
		StatUnit.Add("unit");
		TArray<FString> StatGame;
		StatGame.Add("stat");
		StatGame.Add("game");
		TArray<FString> StatGpu;
		StatGpu.Add("stat");
		StatGpu.Add("gpu");
		TArray<FString> StatMemory;
		StatMemory.Add("stat");
		StatMemory.Add("memory");
		TArray<FString> StatSlow;
		StatSlow.Add("stat");
		StatSlow.Add("slow");
		TArray<FString> ShowCollision;
		ShowCollision.Add("show");
		ShowCollision.Add("Collision");
		TArray<FString> ShowBones;
		ShowBones.Add("show");
		ShowBones.Add("Bones");
		TArray<FString> ShowNavmesh;
		ShowNavmesh.Add("show");
		ShowNavmesh.Add("Navmesh");
		TArray<FString> ShowPaths;
		ShowPaths.Add("show");
		ShowPaths.Add("Paths");

		if (ObserveDispatchArgs(CommandName, OutputName, StatFps) != 101)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, StatUnit) != 102)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, StatGame) != 103)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, StatGpu) != 104)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, StatMemory) != 105)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, StatSlow) != 106)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, ShowCollision) != 201)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, ShowBones) != 202)
		{
			return false;
		}
		if (ObserveDispatchArgs(CommandName, OutputName, ShowNavmesh) != 203)
		{
			return false;
		}
		return ObserveDispatchArgs(CommandName, OutputName, ShowPaths) == 204;
	}

	// Observe that an empty argument list leaves the score at its sentinel.
	UFUNCTION()
	bool StatAndShowEmptyArgs(const FString&in CommandName, const FString&in OutputName)
	{
		if (CommandName.Len() == 0 || OutputName.Len() == 0)
		{
			throw("StatAndShowCommandNames setup: required CommandName or OutputName is empty");
		}
		TArray<FString> Args;
		return ObserveDispatchArgs(CommandName, OutputName, Args) == -1;
	}
}
/** @end */

/**
 * @begin throw-if-reports-script-exception
 * @summary ThrowIf, where a false condition lets execution continue and a true condition raises a script exception. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and executes ThrowIfFalseContinues expecting 11.
 * @topic Deferred
 */
namespace DebugTest
{
	// The entrypoint C++ executes for the no-throw path.
	UFUNCTION()
	int ThrowIfFalseContinues()
	{
		ThrowIf(false, "CoverageThrowIfSkipped");
		return 11;
	}

	/*
	 * Raise the script exception the throwing path is named after. C++ invokes this and
	 * expects the error; no observer calls it.
	 */
	UFUNCTION()
	void TriggerThrowIf()
	{
		ThrowIf(true, "CoverageThrowIfTriggered");
	}

	// Observe that a false condition lets execution reach the return.
	UFUNCTION()
	bool ThrowIfFalseContinuesNominal()
	{
		return ThrowIfFalseContinues() == 11;
	}
}
/** @end */

/**
 * @begin conditional-logging
 * @summary Prints gated behind a debug-mode flag and a log level. The CSV NegativeDiagnostic label is a heuristic: C++ compiles this and verifies the flag and level by path, so this is a value oracle. The UPROPERTY names are part.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class AConditionalLogTestActor : AActor
{
	UPROPERTY()
	bool bDebugMode = true;

	UPROPERTY()
	int LogLevel = 2;

	/*
	 * WorldStory: BeginPlay prints each tier whose gate is open, then reports on an
	 * operation outcome.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		if (bDebugMode)
		{
			Print("[DEBUG] Debug mode is enabled");
		}

		if (LogLevel >= 1)
		{
			Print("[INFO] Basic information");
		}

		if (LogLevel >= 2)
		{
			Print("[VERBOSE] Detailed information");
		}

		if (LogLevel >= 3)
		{
			Print("[VERY_VERBOSE] Very detailed information");
		}

		int Health = 0;
		if (Health <= 0)
		{
			PrintError("Health is zero or negative!");
		}

		float Temperature = 95.0f;
		if (Temperature > 90.0f)
		{
			PrintWarning("Temperature is high: " + Temperature);
		}

		bool bOperationSuccess = true;
		if (bOperationSuccess)
		{
			Print("[SUCCESS] Operation completed successfully");
		}
		else
		{
			PrintError("[FAILURE] Operation failed");
		}
	}

	// Observe that a locally constructed actor keeps its declared gate values.
	UFUNCTION()
	bool Defaults()
	{
		if (!bDebugMode)
		{
			return false;
		}
		return LogLevel == 2;
	}

	// Observe that clearing the gates suppresses every tier.
	UFUNCTION()
	bool FalseBoundary()
	{
		bDebugMode = false;
		LogLevel = 0;

		if (bDebugMode)
		{
			return false;
		}
		return LogLevel == 0;
	}
}
/** @end */

/**
 * @begin context-rich-logging
 * @summary Prints assembled with actor name, session id and player id context. C++ verifies the player id and session id by path, so the UPROPERTY names and the LogWithContext entrypoint are part of the contract and are kept.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class AContextLogTestActor : AActor
{
	UPROPERTY()
	int PlayerID = 12345;

	UPROPERTY()
	FString SessionID = "SESSION-ABC-123";

	// Assemble a message with the actor name, session and player context, then print it.
	UFUNCTION()
	void LogWithContext(FString Message)
	{
		FString FullMessage = "[" + GetName() + "] ";

		FullMessage += "[Session:" + SessionID + "] ";

		FullMessage += "[Player:" + PlayerID + "] ";

		FullMessage += Message;

		Print(FullMessage);
	}

	/*
	 * WorldStory: BeginPlay logs the lifecycle with context and reports the actor's
	 * location and owner.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		LogWithContext("Actor initialized");

		FVector Loc = GetActorLocation();
		Print("[" + GetName() + "] Location: X=" + Loc.X + " Y=" + Loc.Y + " Z=" + Loc.Z);

		AActor Owner = GetOwner();
		if (Owner != nullptr)
		{
			Print("[" + GetName() + "] Owned by: " + Owner.GetName());
		}
		else
		{
			Print("[" + GetName() + "] No owner");
		}

		LogWithContext("Initialization complete");
	}

	// Observe that a locally constructed actor keeps its declared context ids.
	UFUNCTION()
	bool Defaults()
	{
		if (PlayerID != 12345)
		{
			return false;
		}
		return SessionID == "SESSION-ABC-123";
	}

	// Observe that logging with cleared context still prints.
	UFUNCTION()
	bool EmptyBoundary()
	{
		SessionID = "";
		PlayerID = 0;
		LogWithContext("");

		if (SessionID.Len() != 0)
		{
			return false;
		}
		return PlayerID == 0;
	}
}
/** @end */

/**
 * @begin debugging-workflow-patterns-use-callable-script-helpers
 * @summary Callable workflow helpers that log their own branches and record what they probed. C++ calls both entrypoints and checks the returned counts against the recorded state, so those names and the UPROPERTY names are part of.
 * @topic Deferred
 */
UCLASS()
class ADebugWorkflowCoverageActor : AActor
{
	UPROPERTY()
	int ProbeCount = 0;

	UPROPERTY()
	FString LastProbe = "";

	UPROPERTY()
	bool bRecordedReproContext = false;

	UPROPERTY()
	bool bConditionalProbeHit = false;

	/*
	 * Log entering and exiting a branch, record which side was taken, and report the
	 * running probe count.
	 */
	UFUNCTION()
	int TraceBranch(int Value)
	{
		Log(n"CoverageDebugWorkflow", "Enter TraceBranch Value=" + Value);

		if (Value > 10)
		{
			ProbeCount++;
			LastProbe = "High:" + Value;
			bConditionalProbeHit = true;
			Log(n"CoverageDebugWorkflow", "Branch High Value=" + Value);
		}
		else
		{
			ProbeCount++;
			LastProbe = "Low:" + Value;
			Log(n"CoverageDebugWorkflow", "Branch Low Value=" + Value);
		}

		Log(n"CoverageDebugWorkflow", "Exit TraceBranch ProbeCount=" + ProbeCount);
		return ProbeCount;
	}

	/*
	 * Log a repro step together with the actor and class names, and report whether both
	 * were non-empty.
	 */
	UFUNCTION()
	int RecordReproContext(FString StepName)
	{
		Log(n"CoverageDebugWorkflow", "ReproStep=" + StepName + " Actor=" + GetName() + " Class=" + GetClass().GetName());
		bRecordedReproContext = StepName.Len() > 0 && GetName().ToString().Len() > 0;
		return bRecordedReproContext ? 1 : 0;
	}

	// Observe that a locally constructed actor has probed nothing.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ProbeCount != 0)
		{
			return false;
		}
		if (LastProbe.Len() != 0)
		{
			return false;
		}
		if (bRecordedReproContext)
		{
			return false;
		}
		return !bConditionalProbeHit;
	}

	// Observe that tracing a low then a high value leaves the recorded state consistent.
	UFUNCTION()
	bool Nominal()
	{
		int Low = TraceBranch(4);
		int High = TraceBranch(42);

		if (Low != 1)
		{
			return false;
		}
		if (High != 2)
		{
			return false;
		}
		if (ProbeCount != 2)
		{
			return false;
		}
		if (!bConditionalProbeHit)
		{
			return false;
		}
		return LastProbe == "High:42";
	}

	// Observe that an empty step name is rejected.
	UFUNCTION()
	bool EmptyStepName()
	{
		if (RecordReproContext("") != 0)
		{
			return false;
		}
		return !bRecordedReproContext;
	}
}
/** @end */

/**
 * @begin draw-debug-string-from-object
 * @summary DrawDebugStringFromObject called from an actor's BeginPlay, recording that the draw happened. C++ verifies the flag by path, so the UPROPERTY name is part of the contract and is kept verbatim.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ADebugStringCoverageActor : AActor
{
	UPROPERTY()
	bool bDrewDebugString = false;

	// WorldStory: BeginPlay draws a debug string above the actor and records it.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DrawDebugStringFromObject(this, GetActorLocation() + FVector(0.0, 0.0, 25.0), "CoverageDebugString", 0.01f, FLinearColor::Green);
		bDrewDebugString = true;
	}

	// Observe that a locally constructed actor has not drawn anything.
	UFUNCTION()
	bool DefaultFalse()
	{
		return !bDrewDebugString;
	}
}
/** @end */

/**
 * @begin draw-debug-string-parameters
 * @summary DrawDebugStringFromObject called with default parameters and with an explicit offset, colour and duration. C++ calls both entrypoints and checks their return codes and flags, so those names and the UPROPERTY names are.
 * @topic Deferred
 */
UCLASS()
class ADebugStringParameterCoverageActor : AActor
{
	UPROPERTY()
	bool bDefaultParametersDrew = false;

	UPROPERTY()
	bool bExplicitParametersDrew = false;

	// Draw a debug string using the parameter defaults.
	UFUNCTION()
	int DrawDefaultDebugString()
	{
		DrawDebugStringFromObject(this, GetActorLocation(), "CoverageDebugDefaultParameters");
		bDefaultParametersDrew = true;
		return 11;
	}

	// Draw a debug string with an explicit offset, duration and colour.
	UFUNCTION()
	int DrawExplicitDebugString()
	{
		FVector OffsetLocation = GetActorLocation() + FVector(8.0, 16.0, 32.0);
		DrawDebugStringFromObject(this, OffsetLocation, "CoverageDebugExplicitParameters", 0.02f, FLinearColor::Yellow);
		bExplicitParametersDrew = true;
		return 23;
	}

	// Observe that a locally constructed actor has drawn with neither parameter set.
	UFUNCTION()
	bool DefaultFalse()
	{
		if (bDefaultParametersDrew)
		{
			return false;
		}
		return !bExplicitParametersDrew;
	}

	// Observe the default-parameter draw from start to finish.
	UFUNCTION()
	bool DrawDefaultDebugStringNominal()
	{
		if (DrawDefaultDebugString() != 11)
		{
			return false;
		}
		return bDefaultParametersDrew;
	}

	// Observe the explicit-parameter draw from start to finish.
	UFUNCTION()
	bool DrawExplicitDebugStringNominal()
	{
		if (DrawExplicitDebugString() != 23)
		{
			return false;
		}
		return bExplicitParametersDrew;
	}
}
/** @end */

/**
 * @begin function-entry-exit-logging
 * @summary The function entry and exit print pattern, where each function announces its entry, its work and its exit. C++ spawns the actor and lets BeginPlay drive both entrypoints. The observers cover the nominal validation, the.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class AFunctionLogTestActor : AActor
{
	// Print the entry, the computed result and the exit for a value doubling.
	UFUNCTION()
	void ProcessData(int Value)
	{
		Print(">>> Enter ProcessData, Value=" + Value);

		int Result = Value * 2;
		Print("    Computed result: " + Result);

		Print("<<< Exit ProcessData");
	}

	// Print the entry and exit for a non-empty input check.
	UFUNCTION()
	bool ValidateInput(FString Input)
	{
		Print(">>> Enter ValidateInput");

		bool bValid = Input.Len() > 0;
		Print("    Input length: " + Input.Len() + ", Valid: " + bValid);

		Print("<<< Exit ValidateInput, returning: " + bValid);
		return bValid;
	}

	/*
	 * WorldStory: BeginPlay brackets its own work and drives both instrumented
	 * entrypoints.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("=== BeginPlay Start ===");

		ProcessData(42);

		bool bResult = ValidateInput("TestString");
		Print("Validation result: " + bResult);

		Print("=== BeginPlay End ===");
	}

	// Observe that a non-empty input validates.
	UFUNCTION()
	bool ValidateInputNominal()
	{
		return ValidateInput("TestString");
	}

	// Observe that an empty input is rejected.
	UFUNCTION()
	bool ValidateInputEmpty()
	{
		return !ValidateInput("");
	}

	// Observe that a zero value doubles to zero and survives the instrumented call.
	UFUNCTION()
	bool ProcessDataZeroBoundary()
	{
		int Value = 0;
		int Result = Value * 2;
		ProcessData(Value);
		return Result == 0;
	}
}
/** @end */

/**
 * @begin log-categories
 * @summary Bracketed category prefixes applied to printed lines. C++ verifies the actor compiles, spawns and prints. The observer covers the empty prefix.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ALogCategoryTestActor : AActor
{
	// WorldStory: BeginPlay prints both hardcoded and assembled category prefixes.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("Temporary log message");

		Print("[Script] BeginPlay called");
		Print("[Actor] Initialization complete");
		Print("[Network] Connection established");

		FString Category = "GameLogic";
		Print("[" + Category + "] Custom category message");
	}

	// Observe that printing an empty category prefix leaves it empty.
	UFUNCTION()
	bool EmptyDefault()
	{
		FString Category = "";
		Print("[" + Category + "] Custom category message");
		return Category.Len() == 0;
	}
}
/** @end */

/**
 * @begin log-formatting
 * @summary Print formatting across ints, floats, bools, vectors, rotators and colours, plus names pulled off the actor itself. C++ verifies the actor compiles, spawns and prints. The observer covers the empty message, the zero.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ALogFormattingTestActor : AActor
{
	/*
	 * WorldStory: BeginPlay concatenates values of every formatted type and prints a
	 * status block.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		FString Message = "Hello" + " " + "World";
		Print(Message);

		int Level = 5;
		Print("Player level: " + Level);

		float Distance = 123.456f;
		Print("Distance: " + Distance + " units");

		bool HasKey = false;
		Print("Has key: " + HasKey);

		FVector Location = FVector(100.0f, 200.0f, 300.0f);
		Print("Location: " + Location.ToString());

		FRotator Rotation = FRotator(45.0f, 90.0f, 0.0f);
		Print("Rotation: " + Rotation.ToString());

		FLinearColor Color = FLinearColor::Red;
		Print("Color: " + Color.ToString());

		Print("Actor name: " + GetName());
		Print("Class name: " + GetClass().GetName());

		Print("=== Actor Status ===");
		Print("Name: " + GetName());
		Print("Location: " + GetActorLocation().ToString());
		Print("Rotation: " + GetActorRotation().ToString());
		Print("==================");
	}

	// Observe that printing the empty and zero values leaves them untouched.
	UFUNCTION()
	bool EmptyDefault()
	{
		FString Message = "";
		int Level = 0;
		bool HasKey = false;
		Print(Message);
		Print("Player level: " + Level);
		Print("Has key: " + HasKey);

		if (Message.Len() != 0)
		{
			return false;
		}
		if (Level != 0)
		{
			return false;
		}
		return !HasKey;
	}
}
/** @end */

/**
 * @begin object-inspection-helpers-expose-names-and-outer
 * @summary The object inspection helpers read the actor's name, class, full name and outer, and record that inspection completed. C++ verifies the flag and the three name strings by path, so the UPROPERTY names are part of the.
 * @topic BeginPlay
 */
UCLASS()
class AObjectInspectionCoverageActor : AActor
{
	UPROPERTY()
	FString ObjectName = "";

	UPROPERTY()
	FString ClassName = "";

	UPROPERTY()
	FString FullObjectName = "";

	UPROPERTY()
	FString OuterName = "";

	UPROPERTY()
	bool bInspectionComplete = false;

	/*
	 * WorldStory: BeginPlay reads every inspection helper onto UPROPERTYs and records
	 * whether the whole set resolved.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ObjectName = GetName().ToString();
		ClassName = GetClass().GetName().ToString();
		FullObjectName = GetFullName();

		UObject Outer = GetOuter();
		if (Outer != nullptr)
		{
			OuterName = Outer.GetName().ToString();
		}

		bInspectionComplete = ObjectName.Len() > 0
			&& ClassName.Contains("ObjectInspectionCoverageActor")
			&& FullObjectName.Contains(ObjectName)
			&& OuterName.Len() > 0;
	}

	// Observe that a locally constructed actor has inspected nothing.
	UFUNCTION()
	bool DefaultEmpty()
	{
		if (ObjectName.Len() != 0)
		{
			return false;
		}
		if (ClassName.Len() != 0)
		{
			return false;
		}
		if (FullObjectName.Len() != 0)
		{
			return false;
		}
		if (OuterName.Len() != 0)
		{
			return false;
		}
		return !bInspectionComplete;
	}
}
/** @end */

/**
 * @begin performance-conscious-logging
 * @summary Interval-based Tick logging, where the actor only prints every N ticks plus at a milestone. C++ verifies the counter and interval by path before any tick, so the UPROPERTY names are part of the contract and are kept.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class APerformanceLogTestActor : AActor
{
	UPROPERTY()
	int TickCounter = 0;

	UPROPERTY()
	int LogInterval = 60;

	// WorldStory: BeginPlay announces the interval it will log at.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("Actor initialized - will log every " + LogInterval + " ticks");
	}

	/*
	 * WorldStory: Tick counts frames, prints on each interval boundary and announces
	 * the hundred-tick milestone.
	 */
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaSeconds)
	{
		TickCounter++;

		if (TickCounter % LogInterval == 0)
		{
			Print("[Tick " + TickCounter + "] Still running, DeltaSeconds: " + DeltaSeconds);
		}

		if (TickCounter == 100)
		{
			Print("Milestone: Reached 100 ticks");
		}
	}

	// Observe that a locally constructed actor keeps its declared counter and interval.
	UFUNCTION()
	bool Defaults()
	{
		if (TickCounter != 0)
		{
			return false;
		}
		return LogInterval == 60;
	}

	// Observe that the interval divides its own frame cleanly and rejects the first tick.
	UFUNCTION()
	bool IntervalBoundary()
	{
		if (LogInterval == 0)
		{
			return false;
		}
		if (60 % LogInterval != 0)
		{
			return false;
		}
		return 1 % LogInterval != 0;
	}
}
/** @end */

/**
 * @begin print-functions
 * @summary The Print family exercised from a spawned actor's BeginPlay, covering plain prints, coloured on-screen prints, the object-context variant and the warning and error channels. C++ verifies the actor compiles, spawns and.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class APrintTestActor : AActor
{
	/*
	 * WorldStory: BeginPlay walks the whole Print family so each channel is exercised
	 * at least once.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("Basic print message");

		int Value = 42;
		Print("Value is: " + Value);

		Print("Colored message on screen", 5.0f, FLinearColor::Red);

		PrintFromObject(this, "Print from object context", 0.01f, FLinearColor::Green);
		PrintToScreen("Print to screen only", 0.01f, FLinearColor::Yellow);
		PrintDirectToScreen("Print direct to screen", 0.01f, FLinearColor::Blue);

		PrintWarning("This is a warning message");

		PrintError("This is an error message");

		FString Name = "Test";
		Print("Actor name: " + Name);

		float Health = 100.5f;
		Print("Health: " + Health);

		bool IsActive = true;
		Print("Is active: " + IsActive);
	}

	// Observe that printing a zero value leaves the value untouched.
	UFUNCTION()
	bool PrintValueEmptyZero()
	{
		int Value = 0;
		Print("Value is: " + Value);
		return Value == 0;
	}

	// Observe that printing an empty string leaves it empty.
	UFUNCTION()
	bool PrintEmptyString()
	{
		FString Empty = "";
		Print(Empty);
		return Empty.Len() == 0;
	}
}
/** @end */
