/**
 * @version v1
 * @summary An & TArray<bool> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 *
 * MutateRemoveSinglePreservesOrderBool
 */
/**
 * @begin MutateRemoveSinglePreservesOrderBool
 * @summary An & TArray<bool> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 */
void MutateRemoveSinglePreservesOrderBool(TArray<bool>& Values)
{
	Values.RemoveSingle(false);
}
/** @end */
