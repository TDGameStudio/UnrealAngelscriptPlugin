/**
 * @version v1
 * @summary A const& TSet<FName> reports membership after a missing Remove.
 * @topic Containers
 *
 * ReadRemoveMissingFName
 */
/**
 * @begin ReadRemoveMissingFName
 * @summary A const& TSet<FName> reports membership after a missing Remove.
 * @topic Containers
 */
bool ReadRemoveMissingFName(const TSet<FName>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Red"));
}
/** @end */
