/**
 * @version v1
 * @summary An & TSet<int32> receives Remove of a present member.
 * @topic Containers
 *
 * MutateRemoveElementDropsMember
 */
/**
 * @begin MutateRemoveElementDropsMember
 * @summary An & TSet<int32> receives Remove of a present member.
 * @topic Containers
 */
void MutateRemoveElementDropsMember(TSet<int32>& Values)
{
	Values.Remove(1);
}
/** @end */
