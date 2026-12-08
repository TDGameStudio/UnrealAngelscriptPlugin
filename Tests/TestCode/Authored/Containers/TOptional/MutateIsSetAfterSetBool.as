/**
 * @version v1
 * @summary An & TOptional<bool> is unset by Reset.
 * @topic Containers
 *
 * MutateIsSetAfterSetBool
 */
/**
 * @begin MutateIsSetAfterSetBool
 * @summary An & TOptional<bool> is unset by Reset.
 * @topic Containers
 */
void MutateIsSetAfterSetBool(TOptional<bool>& Value)
{
	Value.Reset();
}
/** @end */
