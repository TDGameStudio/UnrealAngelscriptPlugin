/**
 * @version v1
 * @summary An & TArray<FVector> is overwritten in place by Copy.
 * @topic Containers
 *
 * MutateCopyRangeFVector
 */
/**
 * @begin MutateCopyRangeFVector
 * @summary An & TArray<FVector> is overwritten in place by Copy.
 * @topic Containers
 */
void MutateCopyRangeFVector(TArray<FVector>& Values)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Copy(Source, 0, 2, 0);
}
/** @end */
