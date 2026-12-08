/**
 * @version v1
 * @summary An & TMap<int, int> copies a value out and drops the pair.
 * @topic Containers
 *
 * MutateRemoveAndCopyValue
 */
/**
 * @begin MutateRemoveAndCopyValue
 * @summary An & TMap<int, int> copies a value out and drops the pair.
 * @topic Containers
 */
void MutateRemoveAndCopyValue(TMap<int, int>& Values)
{
	int OutValue = -1;
	Values.RemoveAndCopyValue(10, OutValue);
}
/** @end */
