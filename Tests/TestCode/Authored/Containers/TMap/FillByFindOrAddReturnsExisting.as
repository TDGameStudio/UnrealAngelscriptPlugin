/**
 * @version v1
 * @summary An & TMap<int, int> is filled by FindOrAdd with a default, then a later default is ignored.
 * @topic Containers
 *
 * FillByFindOrAddReturnsExisting
 */
/**
 * @begin FillByFindOrAddReturnsExisting
 * @summary An & TMap<int, int> is filled by FindOrAdd with a default, then a later default is ignored.
 * @topic Containers
 */
void FillByFindOrAddReturnsExisting(TMap<int, int>& Result)
{
	Result.FindOrAdd(10, 9);
	Result.FindOrAdd(10, 3);
}
/** @end */
