/**
 * @version v1
 * @summary Writing a member field through a null handle triggers a runtime exception.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * NullFieldWriteRuntimeFail // Writing a member field through a null handle triggers a runtime exception.
 */
/**
 * @begin NullFieldWriteRuntimeFail
 * @summary Writing a member field through a null handle triggers a runtime exception.
 * @topic Language
 */
class FFieldTarget { int32 Value = 0; }
int32 RunNullFieldWrite()
{
	FFieldTarget Target = nullptr;
	Target.Value = 99;
	return Target.Value;
}
/** @end */
