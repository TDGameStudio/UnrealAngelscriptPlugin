/**
 * @version v1
 * @summary An & TMap<FName, int> inserts a missing key by FindOrAdd.
 * @topic Containers
 *
 * MutateFindOrAddInsertsFName
 */
/**
 * @begin MutateFindOrAddInsertsFName
 * @summary An & TMap<FName, int> inserts a missing key by FindOrAdd.
 * @topic Containers
 */
void MutateFindOrAddInsertsFName(TMap<FName, int>& Values)
{
	Values.FindOrAdd(FName("Blue")) = 3;
}
/** @end */
