/**
 * @version v1
 * @summary An & TSet<FName> is filled so Contains can miss an absent member.
 * @topic Containers
 *
 * FillByContainsMissingFName
 */
/**
 * @begin FillByContainsMissingFName
 * @summary An & TSet<FName> is filled so Contains can miss an absent member.
 * @topic Containers
 */
void FillByContainsMissingFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
}
/** @end */
