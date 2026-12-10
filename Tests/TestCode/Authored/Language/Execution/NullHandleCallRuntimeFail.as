/**
 * @summary Calling a method on a null class handle triggers a runtime exception.
 * @topic Language, Execution, RuntimeFail, RuntimeTest
 */

/**
 * @begin NullHandleCallRuntimeFail
 * @summary Calling a method on a null class handle triggers a runtime exception.
 */
class FNullTarget { int32 Ping() { return 1; } }
int32 RunNullHandleCall()
{
	FNullTarget Target = nullptr;
	return Target.Ping();
}
/** @end */
