/**
 * @summary Integer division by zero triggers a runtime exception.
 * @topic Language, Execution, RuntimeFail, CoreTest
 */

/**
 * @begin DivideByZeroIntRuntimeFail
 * @summary Integer division by zero triggers a runtime exception.
 * @expect EntryIntDivZero = throw
 */
int RunIntDivZero(int Denominator)
{
	return 42 / Denominator;
}
int EntryIntDivZero() { return RunIntDivZero(0); }
/** @end */
