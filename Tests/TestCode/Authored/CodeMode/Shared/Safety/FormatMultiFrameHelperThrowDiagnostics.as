/**
 * @version v1
 * @summary Verifies multi-frame AngelScript callstack capture when a nested FullSource helper invokes Throw on invariant failure.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecutionException
 * @topic CodeModeNegative
 * @topic Cap:ExceptionDiagnostics
 *
 * format-multi-frame-helper-throw-diagnostics
 */
/**
 * @begin format-multi-frame-helper-throw-diagnostics
 * @summary Chains three nested FullSource helper functions that emit breadcrumb logs before throwing a structured invariant error.
 * @topic CodeMode
 */
void TriggerInvariantFailure(FString StageName, int32 ObservedCount)
{
	UE_LOGFMT(LogAngelscript, Error, "Invariant failure at stage={} observedCount={}", StageName, ObservedCount);
	Throw(FString::Format("INVARIANT_BREACH[{}]: Expected non-negative count, observed {}.", StageName, ObservedCount));
}

void ComputeAuditStage(FString StageName, int32 RawDelta)
{
	UE_LOGFMT(LogAngelscript, Log, "Entering ComputeAuditStage({}, delta={})", StageName, RawDelta);
	if (RawDelta < 0)
	{
		TriggerInvariantFailure(StageName, RawDelta);
	}
}

void ValidateAuditPipeline(int32 BaselineCount, int32 CurrentCount)
{
	UE_LOGFMT(LogAngelscript, Log, "Validating pipeline delta: baseline={}, current={}", BaselineCount, CurrentCount);
	ComputeAuditStage("ActorBudgetDelta", CurrentCount - BaselineCount);
}

void Main()
{
	ValidateAuditPipeline(100, 84);
	CodeMode::Emit("unreachable-after-helper-throw");
}
/** @end */
