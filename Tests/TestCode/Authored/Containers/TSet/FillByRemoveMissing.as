/**
 * @version v1
 * @summary An & TSet<int32> is filled then Remove of an absent member is a no-op.
 * @topic Containers
 *
 * FillByRemoveMissing
 */
/**
 * @begin FillByRemoveMissing
 * @summary An & TSet<int32> is filled then Remove of an absent member is a no-op.
 * @topic Containers
 */
void FillByRemoveMissing(TSet<int32>& Result)
{
	Result.Add(10);
	Result.Remove(99);
}
/** @end */
