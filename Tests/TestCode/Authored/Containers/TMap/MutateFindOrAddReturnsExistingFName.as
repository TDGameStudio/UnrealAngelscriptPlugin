/**
 * @version v1
 * @summary An & TMap<FName, int> calls FindOrAdd with a default that is ignored for an existing key.
 * @topic Containers
 *
 * MutateFindOrAddReturnsExistingFName
 */
/**
 * @begin MutateFindOrAddReturnsExistingFName
 * @summary An & TMap<FName, int> calls FindOrAdd with a default that is ignored for an existing key.
 * @topic Containers
 */
void MutateFindOrAddReturnsExistingFName(TMap<FName, int>& Values)
{
	Values.FindOrAdd(FName("Delta"), 3);
}
/** @end */
