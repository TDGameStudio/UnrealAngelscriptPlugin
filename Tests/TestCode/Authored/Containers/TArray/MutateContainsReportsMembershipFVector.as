/**
 * @version v1
 * @summary An & TArray<FVector> Adds one value so Contains can see a new member.
 * @topic Containers
 *
 * MutateContainsReportsMembershipFVector
 */
/**
 * @begin MutateContainsReportsMembershipFVector
 * @summary An & TArray<FVector> Adds one value so Contains can see a new member.
 * @topic Containers
 */
void MutateContainsReportsMembershipFVector(TArray<FVector>& Values)
{
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
}
/** @end */
