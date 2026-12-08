/**
 * @version v1
 * @summary An & TArray<bool> is filled then emptied by Reset.
 * @topic Containers
 *
 * FillThenResetBool
 */
/**
 * @begin FillThenResetBool
 * @summary An & TArray<bool> is filled then emptied by Reset.
 * @topic Containers
 */
void FillThenResetBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Reset();
}
/** @end */
