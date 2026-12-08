/**
 * @version v1
 * @summary A const& TArray<bool> reports Contains for both bool values.
 * @topic Containers
 *
 * ReadContainsReportsMembershipBool
 */
/**
 * @begin ReadContainsReportsMembershipBool
 * @summary A const& TArray<bool> reports Contains for both bool values.
 * @topic Containers
 */
bool ReadContainsReportsMembershipBool(const TArray<bool>& Values)
{
	return Values.Contains(false) && Values.Contains(true);
}
/** @end */
