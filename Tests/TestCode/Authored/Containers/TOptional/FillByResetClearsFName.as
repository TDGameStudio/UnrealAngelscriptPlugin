/**
 * @version v1
 * @summary An & TOptional<FName> is set then Reset back to unset.
 * @topic Containers
 *
 * FillByResetClearsFName
 */
/**
 * @begin FillByResetClearsFName
 * @summary An & TOptional<FName> is set then Reset back to unset.
 * @topic Containers
 */
void FillByResetClearsFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
	Result.Reset();
}
/** @end */
