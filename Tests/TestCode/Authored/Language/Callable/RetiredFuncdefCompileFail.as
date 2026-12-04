/**
 * @version v1
 * @summary Retired AngelScript funcdef syntax is rejected by the UE dialect.
 * @topic Language
 * @topic Callable
 * @topic CompileFail
 *
 * RetiredFuncdefCompileFail // Retired AngelScript funcdef syntax is rejected by the UE dialect.
 * RetiredFuncdefCompileFail_variant // Variant check: Retired AngelScript funcdef syntax is rejected by the UE dialect.
 */
/**
 * @begin RetiredFuncdefCompileFail
 * @summary Retired AngelScript funcdef syntax is rejected by the UE dialect.
 * @topic Language
 */
funcdef int32 FCallback(int32 Value);
int32 Run() { return 0; }
/** @end */
/**
 * @begin RetiredFuncdefCompileFail_variant
 * @summary Variant check: Retired AngelScript funcdef syntax is rejected by the UE dialect.
 * @topic Language
 */
// Variant for RetiredFuncdefCompileFail
funcdef int32 FCallback(int32 Value);
int32 Run() { return 0; }
/** @end */
