/**
 * @version v1
 * @summary An & TArray<int32> overwrites Last() in place.
 * @topic Containers
 *
 * MutateLastValidIndex
 */
/**
 * @begin MutateLastValidIndex
 * @summary An & TArray<int32> overwrites Last() in place.
 * @topic Containers
 */
void MutateLastValidIndex(TArray<int32>& Values)
{
	Values.Last() = 99;
}
/** @end */
