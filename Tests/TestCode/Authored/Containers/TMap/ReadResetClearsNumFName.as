/**
 * @version v1
 * @summary A const& TMap<FName, int> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumFName
 */
/**
 * @begin ReadResetClearsNumFName
 * @summary A const& TMap<FName, int> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
