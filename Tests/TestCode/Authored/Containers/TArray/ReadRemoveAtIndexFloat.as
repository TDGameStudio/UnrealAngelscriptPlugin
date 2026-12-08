/**
 * @version v1
 * @summary A const& TArray<float> reports the array after RemoveAt shifted later elements.
 * @topic Containers
 *
 * ReadRemoveAtIndexFloat
 */
/**
 * @begin ReadRemoveAtIndexFloat
 * @summary A const& TArray<float> reports the array after RemoveAt shifted later elements.
 * @topic Containers
 */
bool ReadRemoveAtIndexFloat(const TArray<float>& Values)
{
	return Values.Num() == 2 && Values[0] == 2.0f && Values[1] == 3.0f;
}
/** @end */
