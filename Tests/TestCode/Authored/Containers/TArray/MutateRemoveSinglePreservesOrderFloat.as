/**
 * @version v1
 * @summary An & TArray<float> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 *
 * MutateRemoveSinglePreservesOrderFloat
 */
/**
 * @begin MutateRemoveSinglePreservesOrderFloat
 * @summary An & TArray<float> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 */
void MutateRemoveSinglePreservesOrderFloat(TArray<float>& Values)
{
	Values.RemoveSingle(2.0f);
}
/** @end */
