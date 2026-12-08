/**
 * @version v1
 * @summary An & TMap<int, FVector> Adds one pair so GetKeys Num becomes 3.
 * @topic Containers
 *
 * MutateGetKeysListsPresentKeysFVector
 */
/**
 * @begin MutateGetKeysListsPresentKeysFVector
 * @summary An & TMap<int, FVector> Adds one pair so GetKeys Num becomes 3.
 * @topic Containers
 */
void MutateGetKeysListsPresentKeysFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}
/** @end */
