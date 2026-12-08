/**
 * @version v1
 * @summary An & TOptional<FName> is filled by copy assignment.
 * @topic Containers
 *
 * FillByCopyAssignFName
 */
/**
 * @begin FillByCopyAssignFName
 * @summary An & TOptional<FName> is filled by copy assignment.
 * @topic Containers
 */
void FillByCopyAssignFName(TOptional<FName>& Result)
{
	TOptional<FName> Source;
	Source.Set(FName("Red"));
	Result = Source;
}
/** @end */
