/**
 * @version v1
 * @summary An & TMap<int, FVector> is replaced by assigning a new map.
 * @topic Containers
 *
 * MutateCopyAssignFVector
 */
/**
 * @begin MutateCopyAssignFVector
 * @summary An & TMap<int, FVector> is replaced by assigning a new map.
 * @topic Containers
 */
void MutateCopyAssignFVector(TMap<int, FVector>& Values)
{
	TMap<int, FVector> Source;
	Source.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Source.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Source.Add(3, FVector(0.0f, 0.0f, 1.0f));
	Values = Source;
}
/** @end */
