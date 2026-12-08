/**
 * @version v1
 * @summary An & TMap<FName, int> is filled then Remove drops the middle key.
 * @topic Containers
 *
 * FillByRemoveKeyDropsPairFName
 */
/**
 * @begin FillByRemoveKeyDropsPairFName
 * @summary An & TMap<FName, int> is filled then Remove drops the middle key.
 * @topic Containers
 */
void FillByRemoveKeyDropsPairFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
	Result.Remove(FName("Green"));
}
/** @end */
