/**
 * @summary 64-bit integer division by zero triggers a runtime exception.
 * @topic Language, Execution, RuntimeFail, RuntimeTest
 */

/**
 * @begin DivideByZeroInt64RuntimeFail
 * @summary 64-bit integer division by zero triggers a runtime exception.
 * @topic Deferred
 */
int64 RunInt64DivZero(int64 Denominator)
{
	return 10000000000L / Denominator;
}
int64 EntryInt64DivZero() { return RunInt64DivZero(0); }
/** @end */
