/**
 * @version v1
 * @summary A const& TMap<FName, int> reports pairs inserted by FindOrAdd.
 * @topic Containers
 *
 * ReadFindOrAddInsertsFName
 */
/**
 * @begin ReadFindOrAddInsertsFName
 * @summary A const& TMap<FName, int> reports pairs inserted by FindOrAdd.
 * @topic Containers
 */
bool ReadFindOrAddInsertsFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 3 && Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"));
}
/** @end */
