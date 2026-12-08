/**
 * @version v1
 * @summary An & TMap<FName, int> is filled then Empty clears Num.
 * @topic Containers
 *
 * FillByEmptyClearsNumFName
 */
/**
 * @begin FillByEmptyClearsNumFName
 * @summary An & TMap<FName, int> is filled then Empty clears Num.
 * @topic Containers
 */
void FillByEmptyClearsNumFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
	Result.Empty();
}
/** @end */
