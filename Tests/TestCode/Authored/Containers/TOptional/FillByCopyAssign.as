/**
 * @version v1
 * @summary An & TOptional<int32> is filled by copy assignment.
 * @topic Containers
 *
 * FillByCopyAssign
 */
/**
 * @begin FillByCopyAssign
 * @summary An & TOptional<int32> is filled by copy assignment.
 * @topic Containers
 */
void FillByCopyAssign(TOptional<int32>& Result)
{
	TOptional<int32> Source;
	Source.Set(7);
	Result = Source;
}
/** @end */
