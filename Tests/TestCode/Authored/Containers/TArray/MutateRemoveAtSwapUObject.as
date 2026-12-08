/**
 * @version v1
 * @summary An & TArray<UObject> has its first index deleted by RemoveAtSwap.
 * @topic Containers
 *
 * MutateRemoveAtSwapUObject
 */
/**
 * @begin MutateRemoveAtSwapUObject
 * @summary An & TArray<UObject> has its first index deleted by RemoveAtSwap.
 * @topic Containers
 */
void MutateRemoveAtSwapUObject(TArray<UObject>& Values)
{
	Values.RemoveAtSwap(0);
}
/** @end */
