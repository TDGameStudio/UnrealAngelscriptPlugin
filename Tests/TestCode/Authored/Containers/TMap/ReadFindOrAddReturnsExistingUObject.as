/**
 * @version v1
 * @summary A const& TMap<int, UObject> reports the existing FindOrAdd handle.
 * @topic Containers
 *
 * ReadFindOrAddReturnsExistingUObject
 */
/**
 * @begin ReadFindOrAddReturnsExistingUObject
 * @summary A const& TMap<int, UObject> reports the existing FindOrAdd handle.
 * @topic Containers
 */
bool ReadFindOrAddReturnsExistingUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 1 && Values.Contains(10) && Values[10] != nullptr;
}
/** @end */
