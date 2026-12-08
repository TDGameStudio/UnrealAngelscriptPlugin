/**
 * @version v1
 * @summary An & TMap<FName, int> is filled so Find can copy stored values.
 * @topic Containers
 *
 * FillByFindValueReturnsStoredValueFName
 */
/**
 * @begin FillByFindValueReturnsStoredValueFName
 * @summary An & TMap<FName, int> is filled so Find can copy stored values.
 * @topic Containers
 */
void FillByFindValueReturnsStoredValueFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}
/** @end */
