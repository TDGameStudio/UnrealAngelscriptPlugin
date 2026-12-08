/**
 * @version v1
 * @summary A const& TArray<FString> reports Num of three elements.
 * @topic Containers
 *
 * ReadNumCountsElementsFString
 */
/**
 * @begin ReadNumCountsElementsFString
 * @summary A const& TArray<FString> reports Num of three elements.
 * @topic Containers
 */
bool ReadNumCountsElementsFString(const TArray<FString>& Values)
{
	return Values.Num() == 3;
}
/** @end */
