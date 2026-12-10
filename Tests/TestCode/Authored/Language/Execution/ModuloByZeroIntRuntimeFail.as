/**
 * @summary Integer modulo by zero triggers a runtime exception.
 * @topic Language, Execution, RuntimeFail, CoreTest
 */

/**
 * @begin ModuloByZeroIntRuntimeFail
 * @summary Integer modulo by zero triggers a runtime exception.
 * @expect EntryIntModZero = throw
 */
int RunIntModZero(int Denominator)
{
	return 42 % Denominator;
}
int EntryIntModZero() { return RunIntModZero(0); }
/** @end */
