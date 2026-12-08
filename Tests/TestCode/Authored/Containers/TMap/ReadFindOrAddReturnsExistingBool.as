/**
 * @version v1
 * @summary A const& TMap<int, bool> reports the existing FindOrAdd value.
 * @topic Containers
 *
 * ReadFindOrAddReturnsExistingBool
 */
/**
 * @begin ReadFindOrAddReturnsExistingBool
 * @summary A const& TMap<int, bool> reports the existing FindOrAdd value.
 * @topic Containers
 */
bool ReadFindOrAddReturnsExistingBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(1) && Values[1] == true;
}
/** @end */
