/**
 * @version v1
 * @summary A const& TSet<FString> reports Num of two unique members.
 * @topic Containers
 *
 * ReadNumCountsElementsFString
 */
/**
 * @begin ReadNumCountsElementsFString
 * @summary A const& TSet<FString> reports Num of two unique members.
 * @topic Containers
 */
bool ReadNumCountsElementsFString(const TSet<FString>& Values)
{
	return Values.Num() == 2;
}
/** @end */
