/**
 * @version v1
 * @summary An & TArray<FString> is filled then emptied by Reset.
 * @topic Containers
 *
 * FillThenResetFString
 */
/**
 * @begin FillThenResetFString
 * @summary An & TArray<FString> is filled then emptied by Reset.
 * @topic Containers
 */
void FillThenResetFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Reset();
}
/** @end */
