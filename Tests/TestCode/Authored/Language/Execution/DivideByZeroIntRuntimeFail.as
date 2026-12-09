/**
 * @summary Integer division by zero triggers a runtime exception.
 * @topic Language, Execution, CoreHost, RuntimeFail
 */

/**
 * @begin DivideByZeroIntRuntimeFail
 * @summary Integer division by zero triggers a runtime exception.
 */
int32 RunIntDivZero(int32 Denominator)
{
	return 42 / Denominator;
}
int32 EntryIntDivZero() { return RunIntDivZero(0); }
/** @end */
