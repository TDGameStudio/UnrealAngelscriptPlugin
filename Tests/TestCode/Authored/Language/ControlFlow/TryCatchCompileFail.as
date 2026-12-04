/**
 * @version v1
 * @summary Unsupported try/catch exception syntax is rejected at compile time.
 * @topic Language
 * @topic ControlFlow
 * @topic CompileFail
 *
 * TryCatchCompileFail // Unsupported try/catch exception syntax is rejected at compile time.
 * TryCatchCompileFail_variant // Variant check: Unsupported try/catch exception syntax is rejected at compile time.
 */
/**
 * @begin TryCatchCompileFail
 * @summary Unsupported try/catch exception syntax is rejected at compile time.
 * @topic Language
 */
int32 BadTryCatch()
{
	try { return 1; } catch { return 0; }
}
/** @end */
/**
 * @begin TryCatchCompileFail_variant
 * @summary Variant check: Unsupported try/catch exception syntax is rejected at compile time.
 * @topic Language
 */
// Variant for TryCatchCompileFail
int32 BadTryCatch()
{
	try { return 1; } catch { return 0; }
}
/** @end */
