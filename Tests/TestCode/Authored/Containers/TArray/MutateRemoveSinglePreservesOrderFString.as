/**
 * @version v1
 * @summary An & TArray<FString> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 *
 * MutateRemoveSinglePreservesOrderFString
 */
/**
 * @begin MutateRemoveSinglePreservesOrderFString
 * @summary An & TArray<FString> has its first matching element deleted by RemoveSingle.
 * @topic Containers
 */
void MutateRemoveSinglePreservesOrderFString(TArray<FString>& Values)
{
	Values.RemoveSingle("b");
}
/** @end */
