/**
 * @version v1
 * @summary An & TSet<FName> receives Add so Contains becomes true.
 * @topic Containers
 *
 * MutateContainsReportsMembershipFName
 */
/**
 * @begin MutateContainsReportsMembershipFName
 * @summary An & TSet<FName> receives Add so Contains becomes true.
 * @topic Containers
 */
void MutateContainsReportsMembershipFName(TSet<FName>& Values)
{
	Values.Add(FName("Green"));
}
/** @end */
