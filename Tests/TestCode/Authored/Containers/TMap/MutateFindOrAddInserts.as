/**
 * @version v1
 * @summary An & TMap<int, int> inserts a missing key by FindOrAdd.
 * @topic Containers
 *
 * MutateFindOrAddInserts
 */
/**
 * @begin MutateFindOrAddInserts
 * @summary An & TMap<int, int> inserts a missing key by FindOrAdd.
 * @topic Containers
 */
void MutateFindOrAddInserts(TMap<int, int>& Values)
{
	Values.FindOrAdd(30) = 300;
}
/** @end */
