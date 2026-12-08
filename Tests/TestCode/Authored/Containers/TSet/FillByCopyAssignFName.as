/**
 * @version v1
 * @summary An & TSet<FName> is filled by assigning a local source set.
 * @topic Containers
 *
 * FillByCopyAssignFName
 */
/**
 * @begin FillByCopyAssignFName
 * @summary An & TSet<FName> is filled by assigning a local source set.
 * @topic Containers
 */
void FillByCopyAssignFName(TSet<FName>& Result)
{
	TSet<FName> Source;
	Source.Add(FName("Red"));
	Source.Add(FName("Green"));
	Result = Source;
}
/** @end */
