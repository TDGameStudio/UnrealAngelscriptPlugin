/**
 * @version v1
 * @summary An & TMap<FName, int> is filled with a Contains sequence.
 * @topic Containers
 *
 * FillByContainsKeyFName
 */
/**
 * @begin FillByContainsKeyFName
 * @summary An & TMap<FName, int> is filled with a Contains sequence.
 * @topic Containers
 */
void FillByContainsKeyFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}
/** @end */
