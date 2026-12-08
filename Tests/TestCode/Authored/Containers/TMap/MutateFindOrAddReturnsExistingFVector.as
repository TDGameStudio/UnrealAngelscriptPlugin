/**
 * @version v1
 * @summary An & TMap<int, FVector> calls FindOrAdd with a default that is ignored for an existing key.
 * @topic Containers
 *
 * MutateFindOrAddReturnsExistingFVector
 */
/**
 * @begin MutateFindOrAddReturnsExistingFVector
 * @summary An & TMap<int, FVector> calls FindOrAdd with a default that is ignored for an existing key.
 * @topic Containers
 */
void MutateFindOrAddReturnsExistingFVector(TMap<int, FVector>& Values)
{
	Values.FindOrAdd(1, FVector(9.0f, 9.0f, 9.0f));
}
/** @end */
