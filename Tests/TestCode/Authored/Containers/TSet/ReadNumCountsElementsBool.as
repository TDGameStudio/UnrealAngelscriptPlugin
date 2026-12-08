/**
 * @version v1
 * @summary A const& TSet<bool> reports Num of two unique members.
 * @topic Containers
 *
 * ReadNumCountsElementsBool
 */
/**
 * @begin ReadNumCountsElementsBool
 * @summary A const& TSet<bool> reports Num of two unique members.
 * @topic Containers
 */
bool ReadNumCountsElementsBool(const TSet<bool>& Values)
{
	return Values.Num() == 2;
}
/** @end */
