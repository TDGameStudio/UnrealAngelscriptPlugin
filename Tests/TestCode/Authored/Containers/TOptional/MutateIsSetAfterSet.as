/**
 * @version v1
 * @summary An & TOptional<int32> is unset by Reset.
 * @topic Containers
 *
 * MutateIsSetAfterSet
 */
/**
 * @begin MutateIsSetAfterSet
 * @summary An & TOptional<int32> is unset by Reset.
 * @topic Containers
 */
void MutateIsSetAfterSet(TOptional<int32>& Value)
{
	Value.Reset();
}
/** @end */
