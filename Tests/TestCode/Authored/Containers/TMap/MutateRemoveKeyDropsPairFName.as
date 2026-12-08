/**
 * @version v1
 * @summary An & TMap<FName, int> Removes one present key in place.
 * @topic Containers
 *
 * MutateRemoveKeyDropsPairFName
 */
/**
 * @begin MutateRemoveKeyDropsPairFName
 * @summary An & TMap<FName, int> Removes one present key in place.
 * @topic Containers
 */
void MutateRemoveKeyDropsPairFName(TMap<FName, int>& Values)
{
	Values.Remove(FName("Green"));
}
/** @end */
