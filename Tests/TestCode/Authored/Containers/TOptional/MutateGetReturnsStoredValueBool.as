/**
 * @version v1
 * @summary An & TOptional<bool> is overwritten so Get returns the new stored value.
 * @topic Containers
 *
 * MutateGetReturnsStoredValueBool
 */
/**
 * @begin MutateGetReturnsStoredValueBool
 * @summary An & TOptional<bool> is overwritten so Get returns the new stored value.
 * @topic Containers
 */
void MutateGetReturnsStoredValueBool(TOptional<bool>& Value)
{
	Value.Set(false);
}
/** @end */
