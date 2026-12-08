/**
 * @version v1
 * @summary A const& TSet<bool> reports Append membership.
 * @topic Containers
 *
 * ReadAppendOtherSetBool
 */
/**
 * @begin ReadAppendOtherSetBool
 * @summary A const& TSet<bool> reports Append membership.
 * @topic Containers
 */
bool ReadAppendOtherSetBool(const TSet<bool>& Values)
{
	return Values.Num() == 2 && Values.Contains(true) && Values.Contains(false);
}
/** @end */
