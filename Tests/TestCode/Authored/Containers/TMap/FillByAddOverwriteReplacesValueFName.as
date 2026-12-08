/**
 * @version v1
 * @summary An & TMap<FName, int> is filled by Add then overwrite of the same key.
 * @topic Containers
 *
 * FillByAddOverwriteReplacesValueFName
 */
/**
 * @begin FillByAddOverwriteReplacesValueFName
 * @summary An & TMap<FName, int> is filled by Add then overwrite of the same key.
 * @topic Containers
 */
void FillByAddOverwriteReplacesValueFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Red"), 9);
}
/** @end */
