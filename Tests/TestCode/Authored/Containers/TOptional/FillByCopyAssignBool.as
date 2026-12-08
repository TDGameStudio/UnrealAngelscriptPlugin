/**
 * @version v1
 * @summary An & TOptional<bool> is filled by copy assignment.
 * @topic Containers
 *
 * FillByCopyAssignBool
 */
/**
 * @begin FillByCopyAssignBool
 * @summary An & TOptional<bool> is filled by copy assignment.
 * @topic Containers
 */
void FillByCopyAssignBool(TOptional<bool>& Result)
{
	TOptional<bool> Source;
	Source.Set(true);
	Result = Source;
}
/** @end */
