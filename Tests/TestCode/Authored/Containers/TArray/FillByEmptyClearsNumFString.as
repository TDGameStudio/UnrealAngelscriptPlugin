/**
 * @version v1
 * @summary An & TArray<FString> is filled then Empty clears Num.
 * @topic Containers
 *
 * FillByEmptyClearsNumFString
 */
/**
 * @begin FillByEmptyClearsNumFString
 * @summary An & TArray<FString> is filled then Empty clears Num.
 * @topic Containers
 */
void FillByEmptyClearsNumFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Empty();
}
/** @end */
