/**
 * @version v1
 * @summary A const& TArray<UObject> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumUObject
 */
/**
 * @begin ReadResetClearsNumUObject
 * @summary A const& TArray<UObject> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
