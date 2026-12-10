/**
 * @summary Writing a member field through a null handle triggers a runtime exception.
 * @topic Language, Execution, RuntimeFail, RuntimeTest
 */

/**
 * @begin NullFieldWriteRuntimeFail
 * @summary Writing a member field through a null handle triggers a runtime exception.
 */
class FFieldTarget { int32 Value = 0; }
int32 RunNullFieldWrite()
{
	FFieldTarget Target = nullptr;
	Target.Value = 99;
	return Target.Value;
}
/** @end */
