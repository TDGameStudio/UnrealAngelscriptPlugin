/**
 * @version v1
 * @summary An & TOptional<int32> is overwritten so Get returns the new stored value.
 * @topic Containers
 *
 * MutateGetReturnsStoredValue
 */
/**
 * @begin MutateGetReturnsStoredValue
 * @summary An & TOptional<int32> is overwritten so Get returns the new stored value.
 * @topic Containers
 */
void MutateGetReturnsStoredValue(TOptional<int32>& Value)
{
	Value.Set(11);
}
/** @end */
