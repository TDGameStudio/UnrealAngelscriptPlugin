/**
 * @version v1
 * @summary A const& TMap<FName, int> reports the existing FindOrAdd value.
 * @topic Containers
 *
 * ReadFindOrAddReturnsExistingFName
 */
/**
 * @begin ReadFindOrAddReturnsExistingFName
 * @summary A const& TMap<FName, int> reports the existing FindOrAdd value.
 * @topic Containers
 */
bool ReadFindOrAddReturnsExistingFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Delta")) && Values[FName("Delta")] == 9;
}
/** @end */
