/**
 * @summary Retired AngelScript funcdef syntax is rejected by the UE dialect.
 * @topic Language, Callable, CoreHost, CompileFail
 */

/**
 * @begin RetiredFuncdefCompileFail
 * @summary Retired AngelScript funcdef syntax is rejected by the UE dialect.
 */
funcdef int32 FCallback(int32 Value);
int32 Run() { return 0; }
/** @end */

/**
 * @begin RetiredFuncdefCompileFail_variant
 * @summary Variant check: Retired AngelScript funcdef syntax is rejected by the UE dialect.
 */
// Variant for RetiredFuncdefCompileFail
funcdef int32 FCallback(int32 Value);
int32 Run() { return 0; }
/** @end */
