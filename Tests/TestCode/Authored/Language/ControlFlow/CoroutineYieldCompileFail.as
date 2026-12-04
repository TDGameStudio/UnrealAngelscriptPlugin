/**
 * @version v1
 * @summary Retired coroutine yield syntax is rejected at compile time.
 * @topic Language
 * @topic ControlFlow
 * @topic CompileFail
 *
 * CoroutineYieldCompileFail // Retired coroutine yield syntax is rejected at compile time.
 * CoroutineYieldCompileFail_variant // Variant check: Retired coroutine yield syntax is rejected at compile time.
 */
/**
 * @begin CoroutineYieldCompileFail
 * @summary Retired coroutine yield syntax is rejected at compile time.
 * @topic Language
 */
void BadCoroutine()
{
	yield;
}
/** @end */
/**
 * @begin CoroutineYieldCompileFail_variant
 * @summary Variant check: Retired coroutine yield syntax is rejected at compile time.
 * @topic Language
 */
// Variant for CoroutineYieldCompileFail
void BadCoroutine()
{
	yield;
}
/** @end */
