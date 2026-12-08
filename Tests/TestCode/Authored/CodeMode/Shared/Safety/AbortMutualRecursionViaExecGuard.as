/**
 * @version v1
 * @summary Exercises execution guardrails against unbounded mutual recursion between two FullSource helper functions.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecutionException
 * @topic CodeModeNegative
 * @topic Cap:ExecutionSafety
 *
 * abort-mutual-recursion-via-exec-guard
 */
/**
 * @begin abort-mutual-recursion-via-exec-guard
 * @summary Declares mutually recursive PingStep and PongStep functions that never terminate so the runtime aborts safely on stack or step limit.
 * @topic CodeMode
 */
int32 PingStep(int32 Counter)
{
	if ((Counter % 250) == 0)
	{
		UE_LOGFMT(LogAngelscript, Log, "Mutual recursion ping checkpoint counter={}.", Counter);
	}
	return PongStep(Counter + 1);
}

int32 PongStep(int32 Counter)
{
	return PingStep(Counter + 1);
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "Starting mutual recursion safety guardrail test.");
	int32 FinalValue = PingStep(0);
	CodeMode::Emit(FString::Format("unreachable-final={}", FinalValue));
}
/** @end */
