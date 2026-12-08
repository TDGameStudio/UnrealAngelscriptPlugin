/**
 * @version v1
 * @summary An & TMap<FName, int> Adds one pair so Contains can see a new key.
 * @topic Containers
 *
 * MutateContainsKeyFName
 */
/**
 * @begin MutateContainsKeyFName
 * @summary An & TMap<FName, int> Adds one pair so Contains can see a new key.
 * @topic Containers
 */
void MutateContainsKeyFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}
/** @end */
