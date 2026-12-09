/**
 * @summary A debugger marker probe: a getter that counts each evaluation and a method that requires an argument and is therefore never auto-evaluated. C++ reads the counter through reflection to tell the two apart.
 * @topic Debugger, GameHost, Positive
 */

/**
 * @begin FunctionEvaluationGuards
 * @summary A debugger marker probe: a getter that counts each evaluation and a method that requires an argument and is therefore never auto-evaluated. C++ reads the counter through reflection to tell the two apart.
 */
UCLASS()
class UDebuggerValueGuardProbe : UObject
{
	UPROPERTY()
	int EvalCount = 0;

	/** A getter that records every evaluation it receives. */
	UFUNCTION()
	int GetValue()
	{
		EvalCount += 1;
		return 42;
	}

	/** A method taking an argument, so the debugger must not auto-evaluate it. */
	UFUNCTION()
	int NeedsArg(int Value)
	{
		EvalCount += 100;
		return Value;
	}

	/** Observe that the evaluation counter starts at zero. */
	UFUNCTION()
	bool EvaluationCountStartsAtZero()
	{
		return EvalCount == 0;
	}

	/** Observe that the getter increments by one on each call. */
	UFUNCTION()
	bool GetValueIncrementsOncePerCall()
	{
		if (GetValue() != 42)
		{
			return false;
		}

		GetValue();
		return EvalCount == 2;
	}

	/** Observe that the argument-taking method adds a hundred. */
	UFUNCTION()
	bool NeedsArgAddsHundred()
	{
		if (NeedsArg(7) != 7)
		{
			return false;
		}

		return EvalCount == 100;
	}
}
/** @end */
