/**
 * @version v1
 * @summary A const& TMap<FName, int> reports the remaining pairs after Remove.
 * @topic Containers
 *
 * ReadRemoveKeyDropsPairFName
 */
/**
 * @begin ReadRemoveKeyDropsPairFName
 * @summary A const& TMap<FName, int> reports the remaining pairs after Remove.
 * @topic Containers
 */
bool ReadRemoveKeyDropsPairFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 2 && Values.Contains(FName("Red")) && Values.Contains(FName("Blue")) && !Values.Contains(FName("Green"));
}
/** @end */
