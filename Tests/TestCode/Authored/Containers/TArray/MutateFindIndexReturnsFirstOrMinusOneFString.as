/**
 * @version v1
 * @summary An & TArray<FString> appends a duplicate so FindIndex still hits the first slot.
 * @topic Containers
 *
 * MutateFindIndexReturnsFirstOrMinusOneFString
 */
/**
 * @begin MutateFindIndexReturnsFirstOrMinusOneFString
 * @summary An & TArray<FString> appends a duplicate so FindIndex still hits the first slot.
 * @topic Containers
 */
void MutateFindIndexReturnsFirstOrMinusOneFString(TArray<FString>& Values)
{
	Values.Add("alpha");
}
/** @end */
