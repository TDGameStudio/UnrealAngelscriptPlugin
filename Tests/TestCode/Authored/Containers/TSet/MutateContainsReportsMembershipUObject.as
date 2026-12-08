/**
 * @version v1
 * @summary An & TSet<UObject> receives Add so Contains becomes true.
 * @topic Containers
 *
 * MutateContainsReportsMembershipUObject
 */
/**
 * @begin MutateContainsReportsMembershipUObject
 * @summary An & TSet<UObject> receives Add so Contains becomes true.
 * @topic Containers
 */
UCLASS()
class UTSetMutateContainsReportsMembershipUObjectHost : UObject
{
}

void MutateContainsReportsMembershipUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetMutateContainsReportsMembershipUObjectHost::StaticClass(), FName("MutateContainsReportsMembership_New"), true));
}
/** @end */
