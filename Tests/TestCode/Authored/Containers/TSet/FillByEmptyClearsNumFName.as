/**
 * @version v1
 * @summary An & TSet<FName> is filled then Empty clears Num.
 * @topic Containers
 *
 * FillByEmptyClearsNumFName
 */
/**
 * @begin FillByEmptyClearsNumFName
 * @summary An & TSet<FName> is filled then Empty clears Num.
 * @topic Containers
 */
void FillByEmptyClearsNumFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Empty();
}
/** @end */
