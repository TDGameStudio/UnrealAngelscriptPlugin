/**
 * @version v1
 * @summary An & TArray<FVector> has its first index deleted by RemoveAtSwap.
 * @topic Containers
 *
 * MutateRemoveAtSwapFVector
 */
/**
 * @begin MutateRemoveAtSwapFVector
 * @summary An & TArray<FVector> has its first index deleted by RemoveAtSwap.
 * @topic Containers
 */
void MutateRemoveAtSwapFVector(TArray<FVector>& Values)
{
	Values.RemoveAtSwap(0);
}
/** @end */
