/**
 * @version v1
 * @summary An & TMap<FName, int> copies a value out and drops the pair.
 * @topic Containers
 *
 * MutateRemoveAndCopyValueFName
 */
/**
 * @begin MutateRemoveAndCopyValueFName
 * @summary An & TMap<FName, int> copies a value out and drops the pair.
 * @topic Containers
 */
void MutateRemoveAndCopyValueFName(TMap<FName, int>& Values)
{
	int OutValue = -1;
	Values.RemoveAndCopyValue(FName("Red"), OutValue);
}
/** @end */
