/**
 * @version v1
 * @summary Statements compile-error row mapping, bCompileOnly dry-run non-execution, and runtime Throw exception row mapping.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * compile-error-row-mapping
 * dry-run-non-execution
 * runtime-throw-line-mapping
 */
/**
 * @begin compile-error-row-mapping
 * @summary Statements snippet with a deliberate undefined-symbol error on user row 4 for wrapper-adjusted diagnostic line mapping.
 * @topic CodeMode
 */
int32 ValidCounter = 10;
int32 ScaledCounter = ValidCounter * 2;
UE_LOGFMT(LogAngelscript, Log, "Pre-error line value={}", ScaledCounter);
int32 BrokenResult = UndefinedMetricSymbol + ScaledCounter;
CodeMode::Emit(FString::Format("result={}", BrokenResult));
/** @end */
/**
 * @begin dry-run-non-execution
 * @summary Valid Statements snippet that logs and emits when executed, verifying bCompileOnly dry-run compiles cleanly without running side effects.
 * @topic CodeMode
 */
UE_LOGFMT(LogAngelscript, Log, "Dry-run side-effect log must not fire when bCompileOnly is true.");
CodeMode::Emit("dry-run-executed");
/** @end */
/**
 * @begin runtime-throw-line-mapping
 * @summary Statements snippet raising a runtime script exception via Throw on user row 4 to verify exception line mapping back to user source.
 * @topic CodeMode
 */
int32 Threshold = 50;
int32 Observed = 75;
UE_LOGFMT(LogAngelscript, Log, "Validating observed={} against threshold={}.", Observed, Threshold);
Throw("Observed metric exceeded safety threshold.");
CodeMode::Emit("unreachable-after-throw");
/** @end */
