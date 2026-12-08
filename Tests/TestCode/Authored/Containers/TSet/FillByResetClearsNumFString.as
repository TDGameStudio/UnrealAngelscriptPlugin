/**
 * @version v1
 * @summary An & TSet<FString> is filled then Reset clears Num.
 * @topic Containers
 *
 * FillByResetClearsNumFString
 */
/**
 * @begin FillByResetClearsNumFString
 * @summary An & TSet<FString> is filled then Reset clears Num.
 * @topic Containers
 */
void FillByResetClearsNumFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Reset();
}
/** @end */
