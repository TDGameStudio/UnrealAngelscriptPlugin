/**
 * @version v1
 * @summary An & TArray<int32> is filled then RemoveSingle drops one duplicate.
 * @topic Containers
 *
 * FillByRemoveSinglePreservesOrder
 */
/**
 * @begin FillByRemoveSinglePreservesOrder
 * @summary An & TArray<int32> is filled then RemoveSingle drops one duplicate.
 * @topic Containers
 */
void FillByRemoveSinglePreservesOrder(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(2);
	Result.Add(3);
	Result.RemoveSingle(2);
}
/** @end */
