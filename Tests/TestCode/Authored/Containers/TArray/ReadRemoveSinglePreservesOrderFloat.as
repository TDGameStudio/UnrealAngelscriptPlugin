/**
 * @version v1
 * @summary A const& TArray<float> reports the array after RemoveSingle kept later order.
 * @topic Containers
 *
 * ReadRemoveSinglePreservesOrderFloat
 */
/**
 * @begin ReadRemoveSinglePreservesOrderFloat
 * @summary A const& TArray<float> reports the array after RemoveSingle kept later order.
 * @topic Containers
 */
bool ReadRemoveSinglePreservesOrderFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 1.0f && Values[1] == 2.0f && Values[2] == 3.0f;
}
/** @end */
