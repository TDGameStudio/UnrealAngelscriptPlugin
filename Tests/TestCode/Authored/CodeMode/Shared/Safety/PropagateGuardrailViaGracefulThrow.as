/**
 * @version v1
 * @summary Verifies graceful Throw error propagation with structured diagnostic prefix and preserved pre-throw context logs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecutionException
 * @topic CodeModeNegative
 * @topic Cap:ExceptionDiagnostics
 *
 * propagate-guardrail-via-graceful-throw
 */
/**
 * @begin propagate-guardrail-via-graceful-throw
 * @summary Validates a required session precondition, logs remediation breadcrumbs, and calls Throw with a structured error code.
 * @topic CodeMode
 */
FString RequiredKey = "audit::approvedChangeTicket";
UE_LOGFMT(LogAngelscript, Log, "Checking required precondition key: {}", RequiredKey);

if (!CodeMode::SessionHas(RequiredKey))
{
	UE_LOGFMT(LogAngelscript, Warning, "Precondition failed: missing approved change ticket in CodeMode session.");
	CodeMode::Emit("precondition-check=failed");
	Throw("GUARDRAIL_PRECONDITION_MISSING: Required session key 'audit::approvedChangeTicket' is not set.");
}

FJsonObject Report;
Report.SetStringField("ticket", CodeMode::SessionGet(RequiredKey));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
