/**
 * @version v1
 * @summary An & TMap<int, UObject> copies a handle out and drops the pair.
 * @topic Containers
 *
 * MutateRemoveAndCopyValueUObject
 */
/**
 * @begin MutateRemoveAndCopyValueUObject
 * @summary An & TMap<int, UObject> copies a handle out and drops the pair.
 * @topic Containers
 */
void MutateRemoveAndCopyValueUObject(TMap<int, UObject>& Values)
{
	UObject OutValue = nullptr;
	Values.RemoveAndCopyValue(10, OutValue);
}
/** @end */
