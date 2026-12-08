/**
 * @version v1
 * @summary An & TMap<FName, int> is filled so bracket access can read stored values.
 * @topic Containers
 *
 * FillByIndexAccessFName
 */
/**
 * @begin FillByIndexAccessFName
 * @summary An & TMap<FName, int> is filled so bracket access can read stored values.
 * @topic Containers
 */
void FillByIndexAccessFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}
/** @end */
