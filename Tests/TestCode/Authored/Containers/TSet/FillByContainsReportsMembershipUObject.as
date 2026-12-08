/**
 * @version v1
 * @summary An & TSet<UObject> is filled so Contains can report membership.
 * @topic Containers
 *
 * FillByContainsReportsMembershipUObject
 */
/**
 * @begin FillByContainsReportsMembershipUObject
 * @summary An & TSet<UObject> is filled so Contains can report membership.
 * @topic Containers
 */
UCLASS()
class UTSetFillByContainsReportsMembershipUObjectHost : UObject
{
}

void FillByContainsReportsMembershipUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByContainsReportsMembershipUObjectHost::StaticClass(), FName("FillByContainsReportsMembership_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByContainsReportsMembershipUObjectHost::StaticClass(), FName("FillByContainsReportsMembership_1"), true));
}
/** @end */
