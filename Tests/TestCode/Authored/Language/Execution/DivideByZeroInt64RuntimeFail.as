/**
 * @version v1
 * @summary 64-bit integer division by zero triggers a runtime exception.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * DivideByZeroInt64RuntimeFail // 64-bit integer division by zero triggers a runtime exception.
 */
/**
 * @begin DivideByZeroInt64RuntimeFail
 * @summary 64-bit integer division by zero triggers a runtime exception.
 * @topic Language
 */
int64 RunInt64DivZero(int64 Denominator)
{
	return 10000000000L / Denominator;
}
int64 EntryInt64DivZero() { return RunInt64DivZero(0); }
/** @end */
