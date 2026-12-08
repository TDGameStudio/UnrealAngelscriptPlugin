/**
 * @version v1
 * @summary An & TArray<bool> is reserved in place without changing Num.
 * @topic Containers
 *
 * MutateReserveGrowsMaxWithoutChangingNumBool
 */
/**
 * @begin MutateReserveGrowsMaxWithoutChangingNumBool
 * @summary An & TArray<bool> is reserved in place without changing Num.
 * @topic Containers
 */
void MutateReserveGrowsMaxWithoutChangingNumBool(TArray<bool>& Values)
{
	Values.Reserve(100);
}
/** @end */
