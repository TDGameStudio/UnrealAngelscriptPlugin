/**
 * @version v1
 * @summary An & TSet<FName> receives Remove of a present member.
 * @topic Containers
 *
 * MutateRemoveElementDropsMemberFName
 */
/**
 * @begin MutateRemoveElementDropsMemberFName
 * @summary An & TSet<FName> receives Remove of a present member.
 * @topic Containers
 */
void MutateRemoveElementDropsMemberFName(TSet<FName>& Values)
{
	Values.Remove(FName("Red"));
}
/** @end */
