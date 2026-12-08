/**
 * @version v1
 * @summary Verifies clean execution-guard abort on unbounded recursion while preserving periodic call-depth diagnostic logs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecutionException
 * @topic Cap:ExecutionGuard
 *
 * abort-unbounded-recursion-at-stack-limit
 */
/**
 * @begin abort-unbounded-recursion-at-stack-limit
 * @summary Invokes a non-terminating recursive FullSource helper that logs every 16 frames until aborted by stack or step guards.
 * @topic CodeMode
 */
int32 RecurseForever(int32 Depth)
{
	if ((Depth % 16) == 0)
	{
		UE_LOGFMT(LogAngelscript, Log, "RunawayGuard[recursion]: depth={}", Depth);
	}
	return RecurseForever(Depth + 1) + 1;
}

void Main()
{
	UE_LOGFMT(LogAngelscript, Log, "RunawayGuard[recursion]: entering unbounded recursive descent.");
	int32 Result = RecurseForever(0);
	CodeMode::Emit(FString::Format("unreachable-recursion-result={}", Result));
}
/** @end */
