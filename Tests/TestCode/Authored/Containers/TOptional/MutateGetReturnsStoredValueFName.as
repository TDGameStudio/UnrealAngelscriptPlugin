/**
 * @version v1
 * @summary An & TOptional<FName> is overwritten so Get returns the new stored value.
 * @topic Containers
 *
 * MutateGetReturnsStoredValueFName
 */
/**
 * @begin MutateGetReturnsStoredValueFName
 * @summary An & TOptional<FName> is overwritten so Get returns the new stored value.
 * @topic Containers
 */
void MutateGetReturnsStoredValueFName(TOptional<FName>& Value)
{
	Value.Set(FName("Green"));
}
/** @end */
