/**
 * @version v1
 * @summary An & TArray<FVector> overwrites Last() in place.
 * @topic Containers
 *
 * MutateLastValidIndexFVector
 */
/**
 * @begin MutateLastValidIndexFVector
 * @summary An & TArray<FVector> overwrites Last() in place.
 * @topic Containers
 */
void MutateLastValidIndexFVector(TArray<FVector>& Values)
{
	Values.Last() = FVector(9.0f, 9.0f, 9.0f);
}
/** @end */
