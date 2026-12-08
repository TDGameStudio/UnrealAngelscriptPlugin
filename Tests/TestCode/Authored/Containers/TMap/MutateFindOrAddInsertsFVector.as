/**
 * @version v1
 * @summary An & TMap<int, FVector> inserts a missing key by FindOrAdd.
 * @topic Containers
 *
 * MutateFindOrAddInsertsFVector
 */
/**
 * @begin MutateFindOrAddInsertsFVector
 * @summary An & TMap<int, FVector> inserts a missing key by FindOrAdd.
 * @topic Containers
 */
void MutateFindOrAddInsertsFVector(TMap<int, FVector>& Values)
{
	Values.FindOrAdd(3) = FVector(0.0f, 0.0f, 1.0f);
}
/** @end */
