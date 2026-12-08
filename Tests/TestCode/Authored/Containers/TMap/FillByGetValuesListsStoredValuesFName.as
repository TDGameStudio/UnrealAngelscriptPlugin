/**
 * @version v1
 * @summary An & TMap<FName, int> is filled so GetValues can list stored values.
 * @topic Containers
 *
 * FillByGetValuesListsStoredValuesFName
 */
/**
 * @begin FillByGetValuesListsStoredValuesFName
 * @summary An & TMap<FName, int> is filled so GetValues can list stored values.
 * @topic Containers
 */
void FillByGetValuesListsStoredValuesFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}
/** @end */
