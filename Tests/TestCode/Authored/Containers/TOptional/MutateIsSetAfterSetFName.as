/**
 * @version v1
 * @summary An & TOptional<FName> is unset by Reset.
 * @topic Containers
 *
 * MutateIsSetAfterSetFName
 */
/**
 * @begin MutateIsSetAfterSetFName
 * @summary An & TOptional<FName> is unset by Reset.
 * @topic Containers
 */
void MutateIsSetAfterSetFName(TOptional<FName>& Value)
{
	Value.Reset();
}
/** @end */
