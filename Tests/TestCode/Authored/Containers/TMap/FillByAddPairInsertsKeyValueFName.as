/**
 * @version v1
 * @summary An & TMap<FName, int> is filled by Add of three pairs.
 * @topic Containers
 *
 * FillByAddPairInsertsKeyValueFName
 */
/**
 * @begin FillByAddPairInsertsKeyValueFName
 * @summary An & TMap<FName, int> is filled by Add of three pairs.
 * @topic Containers
 */
void FillByAddPairInsertsKeyValueFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}
/** @end */
