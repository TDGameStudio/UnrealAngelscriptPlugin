/**
 * @version v1
 * @summary An & TArray<UObject> is reserved in place without changing Num.
 * @topic Containers
 *
 * MutateReserveGrowsMaxWithoutChangingNumUObject
 */
/**
 * @begin MutateReserveGrowsMaxWithoutChangingNumUObject
 * @summary An & TArray<UObject> is reserved in place without changing Num.
 * @topic Containers
 */
void MutateReserveGrowsMaxWithoutChangingNumUObject(TArray<UObject>& Values)
{
	Values.Reserve(100);
}
/** @end */
