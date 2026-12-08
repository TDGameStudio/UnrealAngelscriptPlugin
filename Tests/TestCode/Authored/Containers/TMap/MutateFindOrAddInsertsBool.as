/**
 * @version v1
 * @summary An & TMap<int, bool> inserts a missing key by FindOrAdd.
 * @topic Containers
 *
 * MutateFindOrAddInsertsBool
 */
/**
 * @begin MutateFindOrAddInsertsBool
 * @summary An & TMap<int, bool> inserts a missing key by FindOrAdd.
 * @topic Containers
 */
void MutateFindOrAddInsertsBool(TMap<int, bool>& Values)
{
	Values.FindOrAdd(3) = true;
}
/** @end */
