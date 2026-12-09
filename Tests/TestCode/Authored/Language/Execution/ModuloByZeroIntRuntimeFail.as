/**
 * @summary Integer modulo by zero triggers a runtime exception.
 * @topic Language, Execution, CoreHost, RuntimeFail
 */

/**
 * @begin ModuloByZeroIntRuntimeFail
 * @summary Integer modulo by zero triggers a runtime exception.
 */
int32 RunIntModZero(int32 Denominator)
{
	return 42 % Denominator;
}
int32 EntryIntModZero() { return RunIntModZero(0); }
/** @end */
