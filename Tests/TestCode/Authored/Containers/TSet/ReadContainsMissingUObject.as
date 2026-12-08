/**
 * @version v1
 * @summary A const& TSet<UObject> reports Contains false for nullptr.
 * @topic Containers
 *
 * ReadContainsMissingUObject
 */
/**
 * @begin ReadContainsMissingUObject
 * @summary A const& TSet<UObject> reports Contains false for nullptr.
 * @topic Containers
 */
bool ReadContainsMissingUObject(const TSet<UObject>& Values)
{
	return Values.Num() == 1 && !Values.Contains(nullptr);
}
/** @end */
