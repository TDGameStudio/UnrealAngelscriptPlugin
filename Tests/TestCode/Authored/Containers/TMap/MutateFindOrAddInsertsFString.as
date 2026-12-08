/**
 * @version v1
 * @summary An & TMap<FString, int> inserts a missing key by FindOrAdd.
 * @topic Containers
 *
 * MutateFindOrAddInsertsFString
 */
/**
 * @begin MutateFindOrAddInsertsFString
 * @summary An & TMap<FString, int> inserts a missing key by FindOrAdd.
 * @topic Containers
 */
void MutateFindOrAddInsertsFString(TMap<FString, int>& Values)
{
	Values.FindOrAdd("gamma") = 300;
}
/** @end */
