/**
 * @version v1
 * @summary An & TMap<FName, int> is filled by FindOrAdd of three keys.
 * @topic Containers
 *
 * FillByFindOrAddInsertsFName
 */
/**
 * @begin FillByFindOrAddInsertsFName
 * @summary An & TMap<FName, int> is filled by FindOrAdd of three keys.
 * @topic Containers
 */
void FillByFindOrAddInsertsFName(TMap<FName, int>& Result)
{
	Result.FindOrAdd(FName("Red")) = 1;
	Result.FindOrAdd(FName("Green")) = 2;
	Result.FindOrAdd(FName("Blue")) = 3;
}
/** @end */
