/**
 * @version v1
 * @summary A const& TSet<FName> reports Add membership.
 * @topic Containers
 *
 * ReadAddElementIsContainedFName
 */
/**
 * @begin ReadAddElementIsContainedFName
 * @summary A const& TSet<FName> reports Add membership.
 * @topic Containers
 */
bool ReadAddElementIsContainedFName(const TSet<FName>& Values)
{
	return Values.Num() == 3 && Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"));
}
/** @end */
