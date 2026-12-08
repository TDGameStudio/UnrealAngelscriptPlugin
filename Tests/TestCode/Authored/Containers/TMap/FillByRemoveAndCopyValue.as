/**
 * @version v1
 * @summary An & TMap<int, int> is filled then RemoveAndCopyValue drops the pair.
 * @topic Containers
 *
 * FillByRemoveAndCopyValue
 */
/**
 * @begin FillByRemoveAndCopyValue
 * @summary An & TMap<int, int> is filled then RemoveAndCopyValue drops the pair.
 * @topic Containers
 */
void FillByRemoveAndCopyValue(TMap<int, int>& Result)
{
	int OutValue = -1;
	Result.Add(10, 9);
	Result.RemoveAndCopyValue(10, OutValue);
}
/** @end */
