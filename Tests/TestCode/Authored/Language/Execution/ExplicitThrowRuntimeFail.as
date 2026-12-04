/**
 * @version v1
 * @summary Explicit host Throw(FString) aborts script execution with message.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * ExplicitThrowRuntimeFail // Explicit host Throw(FString) aborts script execution with message.
 */
/**
 * @begin ExplicitThrowRuntimeFail
 * @summary Explicit host Throw(FString) aborts script execution with message.
 * @topic Language
 */
int32 RunExplicitThrow()
{
	Throw("Deterministic script failure");
	return 1;
}
/** @end */
