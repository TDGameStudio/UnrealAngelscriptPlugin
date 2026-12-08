/**
 * @version v1
 * @summary An & TSet<FName> is filled then Reset clears Num.
 * @topic Containers
 *
 * FillByResetClearsNumFName
 */
/**
 * @begin FillByResetClearsNumFName
 * @summary An & TSet<FName> is filled then Reset clears Num.
 * @topic Containers
 */
void FillByResetClearsNumFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Reset();
}
/** @end */
