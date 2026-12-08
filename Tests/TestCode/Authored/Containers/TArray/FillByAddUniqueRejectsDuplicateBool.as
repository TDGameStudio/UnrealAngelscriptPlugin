/**
 * @version v1
 * @summary An & TArray<bool> is filled by AddUnique including a skipped duplicate.
 * @topic Containers
 *
 * FillByAddUniqueRejectsDuplicateBool
 */
/**
 * @begin FillByAddUniqueRejectsDuplicateBool
 * @summary An & TArray<bool> is filled by AddUnique including a skipped duplicate.
 * @topic Containers
 */
void FillByAddUniqueRejectsDuplicateBool(TArray<bool>& Result)
{
	Result.AddUnique(true);
	Result.AddUnique(false);
	Result.AddUnique(true);
}
/** @end */
