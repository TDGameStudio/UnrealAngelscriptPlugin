/**
 * @version v1
 * @summary A const& TMap<FString, int> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumFString
 */
/**
 * @begin ReadResetClearsNumFString
 * @summary A const& TMap<FString, int> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
