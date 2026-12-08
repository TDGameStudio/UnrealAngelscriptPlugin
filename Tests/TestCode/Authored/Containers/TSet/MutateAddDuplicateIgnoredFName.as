/**
 * @version v1
 * @summary An & TSet<FName> receives a duplicate Add.
 * @topic Containers
 *
 * MutateAddDuplicateIgnoredFName
 */
/**
 * @begin MutateAddDuplicateIgnoredFName
 * @summary An & TSet<FName> receives a duplicate Add.
 * @topic Containers
 */
void MutateAddDuplicateIgnoredFName(TSet<FName>& Values)
{
	Values.Add(FName("Red"));
}
/** @end */
