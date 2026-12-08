/**
 * @version v1
 * @summary An & TOptional<int32> is overwritten by Set.
 * @topic Containers
 *
 * MutateSetValue
 */
/**
 * @begin MutateSetValue
 * @summary An & TOptional<int32> is overwritten by Set.
 * @topic Containers
 */
void MutateSetValue(TOptional<int32>& Value)
{
	Value.Set(11);
}
/** @end */
