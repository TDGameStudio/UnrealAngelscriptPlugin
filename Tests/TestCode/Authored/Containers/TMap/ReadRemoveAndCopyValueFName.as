/**
 * @version v1
 * @summary A const& TMap<FName, int> reports an empty map after RemoveAndCopyValue.
 * @topic Containers
 *
 * ReadRemoveAndCopyValueFName
 */
/**
 * @begin ReadRemoveAndCopyValueFName
 * @summary A const& TMap<FName, int> reports an empty map after RemoveAndCopyValue.
 * @topic Containers
 */
bool ReadRemoveAndCopyValueFName(const TMap<FName, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
