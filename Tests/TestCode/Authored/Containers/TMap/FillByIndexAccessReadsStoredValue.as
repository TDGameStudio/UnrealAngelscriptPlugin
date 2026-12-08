/**
 * @version v1
 * @summary An & TMap<int, int> is filled so bracket access can read stored values.
 * @topic Containers
 *
 * FillByIndexAccessReadsStoredValue
 */
/**
 * @begin FillByIndexAccessReadsStoredValue
 * @summary An & TMap<int, int> is filled so bracket access can read stored values.
 * @topic Containers
 */
void FillByIndexAccessReadsStoredValue(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}
/** @end */
