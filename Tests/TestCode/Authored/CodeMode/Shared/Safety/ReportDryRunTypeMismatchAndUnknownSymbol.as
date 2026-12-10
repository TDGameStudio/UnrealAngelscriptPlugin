/**
 * @summary Intentionally triggers type-mismatch and undeclared-identifier compile errors to verify multi-diagnostic dry-run reporting.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:CompileFailed, Cap:DryRunDiagnostics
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
