/**
 * @version v1
 * @summary An & TArray<float> is reserved in place without changing Num.
 * @topic Containers
 *
 * MutateReserveGrowsMaxWithoutChangingNumFloat
 */
/**
 * @begin MutateReserveGrowsMaxWithoutChangingNumFloat
 * @summary An & TArray<float> is reserved in place without changing Num.
 * @topic Containers
 */
void MutateReserveGrowsMaxWithoutChangingNumFloat(TArray<float>& Values)
{
	Values.Reserve(100);
}
/** @end */
