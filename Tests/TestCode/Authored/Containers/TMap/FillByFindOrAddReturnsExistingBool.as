/**
 * @version v1
 * @summary An & TMap<int, bool> is filled by FindOrAdd with a default, then a later default is ignored.
 * @topic Containers
 *
 * FillByFindOrAddReturnsExistingBool
 */
/**
 * @begin FillByFindOrAddReturnsExistingBool
 * @summary An & TMap<int, bool> is filled by FindOrAdd with a default, then a later default is ignored.
 * @topic Containers
 */
void FillByFindOrAddReturnsExistingBool(TMap<int, bool>& Result)
{
	Result.FindOrAdd(1, true);
	Result.FindOrAdd(1, false);
}
/** @end */
