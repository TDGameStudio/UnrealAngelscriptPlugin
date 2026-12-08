/**
 * @version v1
 * @summary An & TMap<FName, int> writes an existing key through bracket access.
 * @topic Containers
 *
 * MutateIndexAccessFName
 */
/**
 * @begin MutateIndexAccessFName
 * @summary An & TMap<FName, int> writes an existing key through bracket access.
 * @topic Containers
 */
void MutateIndexAccessFName(TMap<FName, int>& Values)
{
	Values[FName("Red")] = 9;
}
/** @end */
