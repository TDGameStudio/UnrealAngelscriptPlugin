/**
 * @summary Explicit host Throw(FString) aborts script execution with message.
 * @topic Language, Execution, RuntimeFail, RuntimeTest
 */

/**
 * @begin ExplicitThrowRuntimeFail
 * @summary Explicit host Throw(FString) aborts script execution with message.
 */
int32 RunExplicitThrow()
{
	Throw("Deterministic script failure");
	return 1;
}
/** @end */
