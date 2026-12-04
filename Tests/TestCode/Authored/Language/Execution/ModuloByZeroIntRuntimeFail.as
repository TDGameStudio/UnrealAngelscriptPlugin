/**
 * @version v1
 * @summary Integer modulo by zero triggers a runtime exception.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * ModuloByZeroIntRuntimeFail // Integer modulo by zero triggers a runtime exception.
 */
/**
 * @begin ModuloByZeroIntRuntimeFail
 * @summary Integer modulo by zero triggers a runtime exception.
 * @topic Language
 */
int32 RunIntModZero(int32 Denominator)
{
	return 42 % Denominator;
}
int32 EntryIntModZero() { return RunIntModZero(0); }
/** @end */
