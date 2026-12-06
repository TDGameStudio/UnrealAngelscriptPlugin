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
	Error(f"Invariant failure at stage={StageName} observedCount={ObservedCount}");
	Throw(f"INVARIANT_BREACH[{StageName}]: Expected non-negative count, observed {ObservedCount}.");
}

void ComputeAuditStage(FString StageName, int32 RawDelta)
{
	Log(f"Entering ComputeAuditStage({StageName}, delta={RawDelta})");
	if (RawDelta < 0)
	{
		TriggerInvariantFailure(StageName, RawDelta);
	}
}

void ValidateAuditPipeline(int32 BaselineCount, int32 CurrentCount)
{
	Log(f"Validating pipeline delta: baseline={BaselineCount}, current={CurrentCount}");
	ComputeAuditStage("ActorBudgetDelta", CurrentCount - BaselineCount);
}

void Main()
{
	ValidateAuditPipeline(100, 84);
	CodeMode::Emit("unreachable-after-helper-throw");
}
/** @end */
