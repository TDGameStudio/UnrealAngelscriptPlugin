/**
 * @version v1
 * @summary An & TMap<int, int> is filled by Add then overwrite of the same key.
 * @topic Containers
 *
 * FillByAddOverwriteReplacesValue
 */
/**
 * @begin FillByAddOverwriteReplacesValue
 * @summary An & TMap<int, int> is filled by Add then overwrite of the same key.
 * @topic Containers
 */
void FillByAddOverwriteReplacesValue(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(10, 999);
}
/** @end */
