/**
 * @version v1
 * @summary An & TArray<FString> is filled with a FindIndex sequence that repeats the first value.
 * @topic Containers
 *
 * FillByFindIndexReturnsFirstOrMinusOneFString
 */
/**
 * @begin FillByFindIndexReturnsFirstOrMinusOneFString
 * @summary An & TArray<FString> is filled with a FindIndex sequence that repeats the first value.
 * @topic Containers
 */
void FillByFindIndexReturnsFirstOrMinusOneFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("alpha");
}
/** @end */
