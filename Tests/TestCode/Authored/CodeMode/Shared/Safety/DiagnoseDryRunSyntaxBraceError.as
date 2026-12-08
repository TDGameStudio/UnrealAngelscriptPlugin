/**
 * @version v1
 * @summary Verifies exact source line-number mapping when dry-run compilation encounters a missing semicolon and unclosed block.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic CodeModeNegative
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:CompileFailed
 * @topic Cap:DryRunDiagnostics
 *
 * diagnose-dry-run-syntax-brace-error
 */
/**
 * @begin diagnose-dry-run-syntax-brace-error
 * @summary Contains valid preamble statements followed by a deliberate missing semicolon and unclosed brace for diagnostic line mapping.
 * @topic CodeMode
 */
int32 ScannedActors = 12;
int32 FlaggedActors = 3;
UE_LOGFMT(LogAngelscript, Log, "Preamble valid: scanned={}, flagged={}", ScannedActors, FlaggedActors);

if (FlaggedActors > 0)
{
	FString DiagnosticBanner = "Intentional syntax error below"
	UE_LOGFMT(LogAngelscript, Log, "{}", DiagnosticBanner);
/** @end */
