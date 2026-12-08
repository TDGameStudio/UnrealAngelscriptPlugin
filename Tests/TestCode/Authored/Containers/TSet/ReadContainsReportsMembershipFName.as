/**
 * @version v1
 * @summary A const& TSet<FName> reports Contains for a present member.
 * @topic Containers
 *
 * ReadContainsReportsMembershipFName
 */
/**
 * @begin ReadContainsReportsMembershipFName
 * @summary A const& TSet<FName> reports Contains for a present member.
 * @topic Containers
 */
bool ReadContainsReportsMembershipFName(const TSet<FName>& Values)
{
	return Values.Contains(FName("Green"));
}
/** @end */
