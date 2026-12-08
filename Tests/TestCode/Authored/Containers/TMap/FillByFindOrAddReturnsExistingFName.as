/**
 * @version v1
 * @summary An & TMap<FName, int> is filled by FindOrAdd with a default, then a later default is ignored.
 * @topic Containers
 *
 * FillByFindOrAddReturnsExistingFName
 */
/**
 * @begin FillByFindOrAddReturnsExistingFName
 * @summary An & TMap<FName, int> is filled by FindOrAdd with a default, then a later default is ignored.
 * @topic Containers
 */
void FillByFindOrAddReturnsExistingFName(TMap<FName, int>& Result)
{
	Result.FindOrAdd(FName("Delta"), 9);
	Result.FindOrAdd(FName("Delta"), 3);
}
/** @end */
