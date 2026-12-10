/**
 * @summary Verifies dry-run compile diagnostic reporting when attempting to mutate const-qualified vectors and containers.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, CodeModeNegative, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:CompileFailed, Cap:DryRunDiagnostics
 */

/**
 * @begin diagnose-dry-run-const-correctness-violation
 * @summary Attempts to mutate a const FVector member and append to a const TArray<int32> so compile diagnostics pinpoint the exact line.
 * @topic CodeMode
 */
const FVector ImmutableOrigin = FVector(10.0, 20.0, 30.0);
const TArray<int32> ImmutableSamples;

ImmutableOrigin.X = 99.0;
ImmutableSamples.Add(42);
UE_LOGFMT(LogAngelscript, Log, "Const violation should fail before execution: {}", ImmutableOrigin.X);
/** @end */
