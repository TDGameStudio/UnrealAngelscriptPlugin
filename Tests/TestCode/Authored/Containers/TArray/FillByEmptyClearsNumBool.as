/**
 * @version v1
 * @summary An & TArray<bool> is filled then Empty clears Num.
 * @topic Containers
 *
 * FillByEmptyClearsNumBool
 */
/**
 * @begin FillByEmptyClearsNumBool
 * @summary An & TArray<bool> is filled then Empty clears Num.
 * @topic Containers
 */
void FillByEmptyClearsNumBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.Empty();
}
/** @end */
