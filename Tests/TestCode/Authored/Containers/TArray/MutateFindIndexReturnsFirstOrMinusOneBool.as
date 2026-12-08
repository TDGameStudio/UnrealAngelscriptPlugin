/**
 * @version v1
 * @summary An & TArray<bool> appends a duplicate so FindIndex still hits the first slot.
 * @topic Containers
 *
 * MutateFindIndexReturnsFirstOrMinusOneBool
 */
/**
 * @begin MutateFindIndexReturnsFirstOrMinusOneBool
 * @summary An & TArray<bool> appends a duplicate so FindIndex still hits the first slot.
 * @topic Containers
 */
void MutateFindIndexReturnsFirstOrMinusOneBool(TArray<bool>& Values)
{
	Values.Add(false);
}
/** @end */
