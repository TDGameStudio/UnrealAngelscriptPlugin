/**
 * @version v1
 * @summary A const& TMap<int, UObject> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumUObject
 */
/**
 * @begin ReadResetClearsNumUObject
 * @summary A const& TMap<int, UObject> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
