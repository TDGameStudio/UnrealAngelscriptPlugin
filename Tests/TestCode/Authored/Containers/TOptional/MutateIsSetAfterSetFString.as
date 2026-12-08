/**
 * @version v1
 * @summary An & TOptional<FString> is unset by Reset.
 * @topic Containers
 *
 * MutateIsSetAfterSetFString
 */
/**
 * @begin MutateIsSetAfterSetFString
 * @summary An & TOptional<FString> is unset by Reset.
 * @topic Containers
 */
void MutateIsSetAfterSetFString(TOptional<FString>& Value)
{
	Value.Reset();
}
/** @end */
