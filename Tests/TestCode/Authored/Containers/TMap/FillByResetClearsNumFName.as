/**
 * @version v1
 * @summary An & TMap<FName, int> is filled then Reset clears Num.
 * @topic Containers
 *
 * FillByResetClearsNumFName
 */
/**
 * @begin FillByResetClearsNumFName
 * @summary An & TMap<FName, int> is filled then Reset clears Num.
 * @topic Containers
 */
void FillByResetClearsNumFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
	Result.Reset();
}
/** @end */
