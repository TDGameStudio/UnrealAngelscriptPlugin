/**
 * @version v1
 * @summary An & TSet<FVector> receives Add so Contains becomes true.
 * @topic Containers
 *
 * MutateContainsReportsMembershipFVector
 */
/**
 * @begin MutateContainsReportsMembershipFVector
 * @summary An & TSet<FVector> receives Add so Contains becomes true.
 * @topic Containers
 */
void MutateContainsReportsMembershipFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
}
/** @end */
