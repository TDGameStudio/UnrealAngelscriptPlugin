/**
 * @version v1
 * @summary Verifies graceful Throw error propagation with structured diagnostic prefix and preserved pre-throw context logs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:ExceptionDiagnostics
 *
 * propagate-guardrail-violation-via-graceful-throw
 */
/**
 * @begin propagate-guardrail-violation-via-graceful-throw
 * @summary Validates a required session precondition, logs remediation breadcrumbs, and calls Throw with a structured error code.
 * @topic CodeMode
 */
FString RequiredKey = "audit::approvedChangeTicket";
Log(f"Checking required precondition key: {RequiredKey}");

if (!CodeMode::SessionHas(RequiredKey))
{
	Warning("Precondition failed: missing approved change ticket in CodeMode session.");
	CodeMode::Emit("precondition-check=failed");
	Throw("GUARDRAIL_PRECONDITION_MISSING: Required session key 'audit::approvedChangeTicket' is not set.");
}

FJsonObject Report;
Report.SetStringField("ticket", CodeMode::SessionGet(RequiredKey));
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
