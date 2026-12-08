/**
 * @version v1
 * @summary An & TOptional<bool> is set then Reset back to unset.
 * @topic Containers
 *
 * FillByResetClearsBool
 */
/**
 * @begin FillByResetClearsBool
 * @summary An & TOptional<bool> is set then Reset back to unset.
 * @topic Containers
 */
void FillByResetClearsBool(TOptional<bool>& Result)
{
	Result.Set(true);
	Result.Reset();
}
/** @end */
