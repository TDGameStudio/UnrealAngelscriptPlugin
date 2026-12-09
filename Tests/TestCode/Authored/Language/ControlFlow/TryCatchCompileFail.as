/**
 * @summary Unsupported try/catch exception syntax is rejected at compile time.
 * @topic Language, ControlFlow, CoreHost, CompileFail
 */

/**
 * @begin TryCatchCompileFail
 * @summary Unsupported try/catch exception syntax is rejected at compile time.
 */
int32 BadTryCatch()
{
	try { return 1; } catch { return 0; }
}
/** @end */

/**
 * @begin TryCatchCompileFail_variant
 * @summary Variant check: Unsupported try/catch exception syntax is rejected at compile time.
 */
// Variant for TryCatchCompileFail
int32 BadTryCatch()
{
	try { return 1; } catch { return 0; }
}
/** @end */
