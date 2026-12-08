/**
 * @version v1
 * @summary Intentionally triggers type-mismatch and undeclared-identifier compile errors to verify multi-diagnostic dry-run reporting.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:CompileFailed
 * @topic Cap:DryRunDiagnostics
 *
 * report-dry-run-type-mismatch-and-unknown-symbol
 */
/**
 * @begin report-dry-run-type-mismatch-and-unknown-symbol
 * @summary Assigns an FString to an int32 and invokes an undeclared symbol so dry-run compilation reports structured type and lookup diagnostics.
 * @topic CodeMode
 */
int32 BadTypeAssignment = "not-an-integer-value";
FString MissingResult = NonExistentAuditHelper(BadTypeAssignment);
UE_LOGFMT(LogAngelscript, Log, "Unreachable after compile errors: {}", MissingResult);
/** @end */
