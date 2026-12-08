/**
 * @version v1
 * @summary A const& TArray<bool> reports unique AddUnique order.
 * @topic Containers
 *
 * ReadAddUniqueRejectsDuplicateBool
 */
/**
 * @begin ReadAddUniqueRejectsDuplicateBool
 * @summary A const& TArray<bool> reports unique AddUnique order.
 * @topic Containers
 */
bool ReadAddUniqueRejectsDuplicateBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && Values[0] == true && Values[1] == false;
}
/** @end */
