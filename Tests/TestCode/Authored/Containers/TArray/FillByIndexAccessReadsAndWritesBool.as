/**
 * @version v1
 * @summary An & TArray<bool> is filled then [] writes one slot.
 * @topic Containers
 *
 * FillByIndexAccessReadsAndWritesBool
 */
/**
 * @begin FillByIndexAccessReadsAndWritesBool
 * @summary An & TArray<bool> is filled then [] writes one slot.
 * @topic Containers
 */
void FillByIndexAccessReadsAndWritesBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result[1] = false;
}
/** @end */
