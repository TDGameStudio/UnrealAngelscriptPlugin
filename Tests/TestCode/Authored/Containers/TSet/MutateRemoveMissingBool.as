/**
 * @version v1
 * @summary An & TSet<bool> receives Remove of an absent member.
 * @topic Containers
 *
 * MutateRemoveMissingBool
 */
/**
 * @begin MutateRemoveMissingBool
 * @summary An & TSet<bool> receives Remove of an absent member.
 * @topic Containers
 */
void MutateRemoveMissingBool(TSet<bool>& Values)
{
	Values.Remove(false);
}
/** @end */
