/**
 * @version v1
 * @summary An & TMap<int, FVector> is filled so Num becomes 3.
 * @topic Containers
 *
 * FillByNumCountsPairsFVector
 */
/**
 * @begin FillByNumCountsPairsFVector
 * @summary An & TMap<int, FVector> is filled so Num becomes 3.
 * @topic Containers
 */
void FillByNumCountsPairsFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}
/** @end */
