/**
 * @version v1
 * @summary A const& TSet<FName> reports a single unique member after duplicate Add.
 * @topic Containers
 *
 * ReadAddDuplicateIgnoredFName
 */
/**
 * @begin ReadAddDuplicateIgnoredFName
 * @summary A const& TSet<FName> reports a single unique member after duplicate Add.
 * @topic Containers
 */
bool ReadAddDuplicateIgnoredFName(const TSet<FName>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Red"));
}
/** @end */
