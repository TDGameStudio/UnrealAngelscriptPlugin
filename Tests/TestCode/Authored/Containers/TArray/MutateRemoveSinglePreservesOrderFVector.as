/**
 * @version v1
 * @summary An & TArray<FVector> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 *
 * MutateRemoveSinglePreservesOrderFVector
 */
/**
 * @begin MutateRemoveSinglePreservesOrderFVector
 * @summary An & TArray<FVector> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 */
void MutateRemoveSinglePreservesOrderFVector(TArray<FVector>& Values)
{
	Values.RemoveSingle(FVector(0.0f, 1.0f, 0.0f));
}
/** @end */
