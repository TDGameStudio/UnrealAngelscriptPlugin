/**
 * @version v1
 * @summary An & TMap<int, FVector> Adds one pair so Contains can see a new key.
 * @topic Containers
 *
 * MutateContainsKeyFVector
 */
/**
 * @begin MutateContainsKeyFVector
 * @summary An & TMap<int, FVector> Adds one pair so Contains can see a new key.
 * @topic Containers
 */
void MutateContainsKeyFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}
/** @end */
