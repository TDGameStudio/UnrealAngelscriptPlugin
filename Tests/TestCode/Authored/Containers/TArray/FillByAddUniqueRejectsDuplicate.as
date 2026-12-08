/**
 * @version v1
 * @summary An & TArray<int32> is filled by AddUnique including a skipped duplicate.
 * @topic Containers
 *
 * FillByAddUniqueRejectsDuplicate
 */
/**
 * @begin FillByAddUniqueRejectsDuplicate
 * @summary An & TArray<int32> is filled by AddUnique including a skipped duplicate.
 * @topic Containers
 */
void FillByAddUniqueRejectsDuplicate(TArray<int32>& Result)
{
	Result.AddUnique(10);
	Result.AddUnique(20);
	Result.AddUnique(10);
	Result.AddUnique(30);
}
/** @end */
