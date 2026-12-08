/**
 * @version v1
 * @summary An & TMap<FName, int> Adds one pair so Find can hit a new key.
 * @topic Containers
 *
 * MutateFindValueReturnsStoredValueFName
 */
/**
 * @begin MutateFindValueReturnsStoredValueFName
 * @summary An & TMap<FName, int> Adds one pair so Find can hit a new key.
 * @topic Containers
 */
void MutateFindValueReturnsStoredValueFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}
/** @end */
