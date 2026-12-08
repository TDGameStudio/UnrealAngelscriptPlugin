/**
 * @version v1
 * @summary An & TSet<FName> receives Remove of an absent member.
 * @topic Containers
 *
 * MutateRemoveMissingFName
 */
/**
 * @begin MutateRemoveMissingFName
 * @summary An & TSet<FName> receives Remove of an absent member.
 * @topic Containers
 */
void MutateRemoveMissingFName(TSet<FName>& Values)
{
	Values.Remove(FName("Missing"));
}
/** @end */
