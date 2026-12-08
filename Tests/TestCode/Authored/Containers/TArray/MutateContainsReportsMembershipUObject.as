/**
 * @version v1
 * @summary An & TArray<UObject> Adds one NewObject so Contains can see a new identity.
 * @topic Containers
 *
 * MutateContainsReportsMembershipUObject
 */
/**
 * @begin MutateContainsReportsMembershipUObject
 * @summary An & TArray<UObject> Adds one NewObject so Contains can see a new identity.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateContainsReportsMembershipUObjectHost : UObject
{
}

void MutateContainsReportsMembershipUObject(TArray<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTArrayMutateContainsReportsMembershipUObjectHost::StaticClass(), FName("MutateContains_Tail"), true));
}
/** @end */
