/**
 * @version v1
 * @summary A const& TSet<FName> reports Num of two unique members.
 * @topic Containers
 *
 * ReadNumCountsElementsFName
 */
/**
 * @begin ReadNumCountsElementsFName
 * @summary A const& TSet<FName> reports Num of two unique members.
 * @topic Containers
 */
bool ReadNumCountsElementsFName(const TSet<FName>& Values)
{
	return Values.Num() == 2;
}
/** @end */
