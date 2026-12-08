/**
 * @version v1
 * @summary A const& TMap<FString, int> reports an empty map after RemoveAndCopyValue.
 * @topic Containers
 *
 * ReadRemoveAndCopyValueFString
 */
/**
 * @begin ReadRemoveAndCopyValueFString
 * @summary A const& TMap<FString, int> reports an empty map after RemoveAndCopyValue.
 * @topic Containers
 */
bool ReadRemoveAndCopyValueFString(const TMap<FString, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
