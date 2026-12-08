/**
 * @version v1
 * @summary A const& TSet<UObject> reports Num of two unique members.
 * @topic Containers
 *
 * ReadNumCountsElementsUObject
 */
/**
 * @begin ReadNumCountsElementsUObject
 * @summary A const& TSet<UObject> reports Num of two unique members.
 * @topic Containers
 */
bool ReadNumCountsElementsUObject(const TSet<UObject>& Values)
{
	return Values.Num() == 2;
}
/** @end */
