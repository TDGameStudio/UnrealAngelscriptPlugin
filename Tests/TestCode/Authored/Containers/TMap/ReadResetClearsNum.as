/**
 * @version v1
 * @summary A const& TMap<int, int> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNum
 */
/**
 * @begin ReadResetClearsNum
 * @summary A const& TMap<int, int> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNum(const TMap<int, int>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
