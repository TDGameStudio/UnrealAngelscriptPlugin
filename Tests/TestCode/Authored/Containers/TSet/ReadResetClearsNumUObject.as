/**
 * @version v1
 * @summary A const& TSet<UObject> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumUObject
 */
/**
 * @begin ReadResetClearsNumUObject
 * @summary A const& TSet<UObject> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumUObject(const TSet<UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
