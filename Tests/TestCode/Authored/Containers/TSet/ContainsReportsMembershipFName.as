/**
 * @version v1
 * @summary Contains is true for an FName member that was added.
 * @topic Containers
 *
 * ContainsReportsMembershipFName
 */
/**
 * @begin ContainsReportsMembershipFName
 * @summary Contains is true for an FName member that was added.
 * @topic Containers
 */
bool ContainsReportsMembershipFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	return Values.Contains(FName("Green"));
}
/** @end */
