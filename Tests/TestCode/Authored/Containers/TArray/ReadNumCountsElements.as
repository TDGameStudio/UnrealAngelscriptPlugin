/**
 * @version v1
 * @summary A const& TArray<int32> reports Num of three elements.
 * @topic Containers
 *
 * ReadNumCountsElements
 */
/**
 * @begin ReadNumCountsElements
 * @summary A const& TArray<int32> reports Num of three elements.
 * @topic Containers
 */
bool ReadNumCountsElements(const TArray<int32>& Values)
{
	return Values.Num() == 3;
}
/** @end */
