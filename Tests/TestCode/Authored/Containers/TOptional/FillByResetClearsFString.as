/**
 * @version v1
 * @summary An & TOptional<FString> is set then Reset back to unset.
 * @topic Containers
 *
 * FillByResetClearsFString
 */
/**
 * @begin FillByResetClearsFString
 * @summary An & TOptional<FString> is set then Reset back to unset.
 * @topic Containers
 */
void FillByResetClearsFString(TOptional<FString>& Result)
{
	Result.Set("alpha");
	Result.Reset();
}
/** @end */
