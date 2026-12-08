/**
 * @version v1
 * @summary An & TMap<FString, int> is filled so Find can copy stored values.
 * @topic Containers
 *
 * FillByFindValueReturnsStoredValueFString
 */
/**
 * @begin FillByFindValueReturnsStoredValueFString
 * @summary An & TMap<FString, int> is filled so Find can copy stored values.
 * @topic Containers
 */
void FillByFindValueReturnsStoredValueFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}
/** @end */
