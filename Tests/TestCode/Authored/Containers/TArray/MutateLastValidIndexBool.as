/**
 * @version v1
 * @summary An & TArray<bool> overwrites Last() in place.
 * @topic Containers
 *
 * MutateLastValidIndexBool
 */
/**
 * @begin MutateLastValidIndexBool
 * @summary An & TArray<bool> overwrites Last() in place.
 * @topic Containers
 */
void MutateLastValidIndexBool(TArray<bool>& Values)
{
	Values.Last() = true;
}
/** @end */
