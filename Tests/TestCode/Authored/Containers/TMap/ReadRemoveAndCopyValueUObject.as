/**
 * @version v1
 * @summary A const& TMap<int, UObject> reports an empty map after RemoveAndCopyValue.
 * @topic Containers
 *
 * ReadRemoveAndCopyValueUObject
 */
/**
 * @begin ReadRemoveAndCopyValueUObject
 * @summary A const& TMap<int, UObject> reports an empty map after RemoveAndCopyValue.
 * @topic Containers
 */
bool ReadRemoveAndCopyValueUObject(const TMap<int, UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
