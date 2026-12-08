/**
 * @version v1
 * @summary Intentionally triggers a syntax error during bCompileOnly dry-run to verify compiler diagnostic line and column mapping.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:CompileFailed
 * @topic Cap:DryRunDiagnostics
 *
 * report-dry-run-syntax-error-with-line-mapping
 */
/**
 * @begin report-dry-run-syntax-error-with-line-mapping
 * @summary Omits a statement semicolon on a known line so bCompileOnly diagnostics map the syntax error back to the exact user source line.
 * @topic CodeMode
 */
int32 ValidPrefixCount = 10;
FString DiagnosticLabel = "dry-run-syntax-line-probe";
int32 BrokenStatement = ValidPrefixCount + 5
UE_LOGFMT(LogAngelscript, Log, "Unreachable after syntax error: {} {}", DiagnosticLabel, BrokenStatement);
/** @end */
