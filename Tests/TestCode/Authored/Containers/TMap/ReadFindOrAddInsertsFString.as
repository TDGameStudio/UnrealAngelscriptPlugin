/**
 * @version v1
 * @summary A const& TMap<FString, int> reports pairs inserted by FindOrAdd.
 * @topic Containers
 *
 * ReadFindOrAddInsertsFString
 */
/**
 * @begin ReadFindOrAddInsertsFString
 * @summary A const& TMap<FString, int> reports pairs inserted by FindOrAdd.
 * @topic Containers
 */
bool ReadFindOrAddInsertsFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma");
}
/** @end */
