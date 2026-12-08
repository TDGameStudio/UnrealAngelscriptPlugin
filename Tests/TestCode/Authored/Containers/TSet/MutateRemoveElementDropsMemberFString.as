/**
 * @version v1
 * @summary An & TSet<FString> receives Remove of a present member.
 * @topic Containers
 *
 * MutateRemoveElementDropsMemberFString
 */
/**
 * @begin MutateRemoveElementDropsMemberFString
 * @summary An & TSet<FString> receives Remove of a present member.
 * @topic Containers
 */
void MutateRemoveElementDropsMemberFString(TSet<FString>& Values)
{
	Values.Remove("alpha");
}
/** @end */
