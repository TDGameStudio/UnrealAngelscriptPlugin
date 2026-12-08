/**
 * @version v1
 * @summary An & TMap<FName, int> is filled then RemoveAndCopyValue drops the pair.
 * @topic Containers
 *
 * FillByRemoveAndCopyValueFName
 */
/**
 * @begin FillByRemoveAndCopyValueFName
 * @summary An & TMap<FName, int> is filled then RemoveAndCopyValue drops the pair.
 * @topic Containers
 */
void FillByRemoveAndCopyValueFName(TMap<FName, int>& Result)
{
	int OutValue = -1;
	Result.Add(FName("Red"), 9);
	Result.RemoveAndCopyValue(FName("Red"), OutValue);
}
/** @end */
