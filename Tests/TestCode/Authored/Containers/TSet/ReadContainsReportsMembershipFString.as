/**
 * @version v1
 * @summary A const& TSet<FString> reports Contains for a present member.
 * @topic Containers
 *
 * ReadContainsReportsMembershipFString
 */
/**
 * @begin ReadContainsReportsMembershipFString
 * @summary A const& TSet<FString> reports Contains for a present member.
 * @topic Containers
 */
bool ReadContainsReportsMembershipFString(const TSet<FString>& Values)
{
	return Values.Contains("beta");
}
/** @end */
