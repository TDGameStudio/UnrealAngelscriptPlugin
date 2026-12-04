/**
 * @version v1
 * @summary Integer division by zero triggers a runtime exception.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * DivideByZeroIntRuntimeFail // Integer division by zero triggers a runtime exception.
 */
/**
 * @begin DivideByZeroIntRuntimeFail
 * @summary Integer division by zero triggers a runtime exception.
 * @topic Language
 */
int32 RunIntDivZero(int32 Denominator)
{
	return 42 / Denominator;
}
int32 EntryIntDivZero() { return RunIntDivZero(0); }
/** @end */
