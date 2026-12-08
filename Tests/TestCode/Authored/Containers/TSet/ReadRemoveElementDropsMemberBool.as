/**
 * @version v1
 * @summary A const& TSet<bool> reports membership after Remove.
 * @topic Containers
 *
 * ReadRemoveElementDropsMemberBool
 */
/**
 * @begin ReadRemoveElementDropsMemberBool
 * @summary A const& TSet<bool> reports membership after Remove.
 * @topic Containers
 */
bool ReadRemoveElementDropsMemberBool(const TSet<bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(false) && !Values.Contains(true);
}
/** @end */
