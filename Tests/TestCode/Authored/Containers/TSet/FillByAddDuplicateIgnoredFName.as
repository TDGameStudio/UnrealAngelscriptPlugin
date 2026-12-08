/**
 * @version v1
 * @summary An & TSet<FName> is filled by Add including a skipped duplicate.
 * @topic Containers
 *
 * FillByAddDuplicateIgnoredFName
 */
/**
 * @begin FillByAddDuplicateIgnoredFName
 * @summary An & TSet<FName> is filled by Add including a skipped duplicate.
 * @topic Containers
 */
void FillByAddDuplicateIgnoredFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Red"));
}
/** @end */
