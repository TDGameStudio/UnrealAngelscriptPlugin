/**
 * @version v1
 * @summary An & TSet<FString> is filled then Remove of an absent member is a no-op.
 * @topic Containers
 *
 * FillByRemoveMissingFString
 */
/**
 * @begin FillByRemoveMissingFString
 * @summary An & TSet<FString> is filled then Remove of an absent member is a no-op.
 * @topic Containers
 */
void FillByRemoveMissingFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Remove("missing");
}
/** @end */
