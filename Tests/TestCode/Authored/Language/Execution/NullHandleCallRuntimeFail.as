/**
 * @version v1
 * @summary Calling a method on a null class handle triggers a runtime exception.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * NullHandleCallRuntimeFail // Calling a method on a null class handle triggers a runtime exception.
 */
/**
 * @begin NullHandleCallRuntimeFail
 * @summary Calling a method on a null class handle triggers a runtime exception.
 * @topic Language
 */
class FNullTarget { int32 Ping() { return 1; } }
int32 RunNullHandleCall()
{
	FNullTarget Target = nullptr;
	return Target.Ping();
}
/** @end */
