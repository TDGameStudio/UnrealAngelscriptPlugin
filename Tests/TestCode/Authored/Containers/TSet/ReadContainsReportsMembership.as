/**
 * @version v1
 * @summary A const& TSet<int32> reports Contains for a present member.
 * @topic Containers
 *
 * ReadContainsReportsMembership
 */
/**
 * @begin ReadContainsReportsMembership
 * @summary A const& TSet<int32> reports Contains for a present member.
 * @topic Containers
 */
bool ReadContainsReportsMembership(const TSet<int32>& Values)
{
	return Values.Contains(2);
}
/** @end */
