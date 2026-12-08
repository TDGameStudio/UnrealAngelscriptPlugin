/**
 * @version v1
 * @summary A const& TSet<FName> reports Contains false for an absent member.
 * @topic Containers
 *
 * ReadContainsMissingFName
 */
/**
 * @begin ReadContainsMissingFName
 * @summary A const& TSet<FName> reports Contains false for an absent member.
 * @topic Containers
 */
bool ReadContainsMissingFName(const TSet<FName>& Values)
{
	return !Values.Contains(FName("Missing")) && Values.Contains(FName("Red"));
}
/** @end */
