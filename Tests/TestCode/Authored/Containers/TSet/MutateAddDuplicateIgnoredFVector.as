/**
 * @version v1
 * @summary An & TSet<FVector> receives a duplicate Add.
 * @topic Containers
 *
 * MutateAddDuplicateIgnoredFVector
 */
/**
 * @begin MutateAddDuplicateIgnoredFVector
 * @summary An & TSet<FVector> receives a duplicate Add.
 * @topic Containers
 */
void MutateAddDuplicateIgnoredFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
}
/** @end */
