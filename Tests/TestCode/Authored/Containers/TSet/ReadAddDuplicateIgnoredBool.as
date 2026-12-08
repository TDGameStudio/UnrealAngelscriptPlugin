/**
 * @version v1
 * @summary A const& TSet<bool> reports a single unique member after duplicate Add.
 * @topic Containers
 *
 * ReadAddDuplicateIgnoredBool
 */
/**
 * @begin ReadAddDuplicateIgnoredBool
 * @summary A const& TSet<bool> reports a single unique member after duplicate Add.
 * @topic Containers
 */
bool ReadAddDuplicateIgnoredBool(const TSet<bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(true);
}
/** @end */
