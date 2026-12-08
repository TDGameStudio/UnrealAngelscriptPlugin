/**
 * @version v1
 * @summary A const& TArray<float> reports Num of three elements.
 * @topic Containers
 *
 * ReadNumCountsElementsFloat
 */
/**
 * @begin ReadNumCountsElementsFloat
 * @summary A const& TArray<float> reports Num of three elements.
 * @topic Containers
 */
bool ReadNumCountsElementsFloat(const TArray<float>& Values)
{
	return Values.Num() == 3;
}
/** @end */
