/**
 * @summary Retired coroutine yield syntax is rejected at compile time.
 * @topic Language, ControlFlow, CoreHost, CompileFail
 */

/**
 * @begin CoroutineYieldCompileFail
 * @summary Retired coroutine yield syntax is rejected at compile time.
 */
void BadCoroutine()
{
	yield;
}
/** @end */

/**
 * @begin CoroutineYieldCompileFail_variant
 * @summary Variant check: Retired coroutine yield syntax is rejected at compile time.
 */
// Variant for CoroutineYieldCompileFail
void BadCoroutine()
{
	yield;
}
/** @end */
