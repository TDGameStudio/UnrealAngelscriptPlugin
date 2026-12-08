/**
 * @version v1
 * @summary An & TSet<FName> is filled then Remove of an absent member is a no-op.
 * @topic Containers
 *
 * FillByRemoveMissingFName
 */
/**
 * @begin FillByRemoveMissingFName
 * @summary An & TSet<FName> is filled then Remove of an absent member is a no-op.
 * @topic Containers
 */
void FillByRemoveMissingFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Remove(FName("Missing"));
}
/** @end */
