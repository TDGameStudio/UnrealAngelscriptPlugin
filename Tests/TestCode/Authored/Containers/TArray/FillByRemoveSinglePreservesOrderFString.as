/**
 * @version v1
 * @summary An & TArray<FString> is filled then RemoveSingle drops one duplicate.
 * @topic Containers
 *
 * FillByRemoveSinglePreservesOrderFString
 */
/**
 * @begin FillByRemoveSinglePreservesOrderFString
 * @summary An & TArray<FString> is filled then RemoveSingle drops one duplicate.
 * @topic Containers
 */
void FillByRemoveSinglePreservesOrderFString(TArray<FString>& Result)
{
	Result.Add("a");
	Result.Add("b");
	Result.Add("b");
	Result.Add("c");
	Result.RemoveSingle("b");
}
/** @end */
