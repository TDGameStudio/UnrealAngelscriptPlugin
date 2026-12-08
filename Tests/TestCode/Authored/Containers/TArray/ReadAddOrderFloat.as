/**
 * @version v1
 * @summary A const& TArray<float> reports Add insertion order.
 * @topic Containers
 *
 * ReadAddOrderFloat
 */
/**
 * @begin ReadAddOrderFloat
 * @summary A const& TArray<float> reports Add insertion order.
 * @topic Containers
 */
bool ReadAddOrderFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 10.0f && Values[1] == 20.0f && Values[2] == 30.0f;
}
/** @end */
