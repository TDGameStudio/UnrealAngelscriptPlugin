/**
 * @version v1
 * @summary An & TArray<UObject> is filled with three NewObject handles.
 * @topic Containers
 *
 * FillByContainsReportsMembershipUObject
 */
/**
 * @begin FillByContainsReportsMembershipUObject
 * @summary An & TArray<UObject> is filled with three NewObject handles.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByContainsReportsMembershipUObjectHost : UObject
{
}

void FillByContainsReportsMembershipUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByContainsReportsMembershipUObjectHost::StaticClass(), FName("FillByContains_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByContainsReportsMembershipUObjectHost::StaticClass(), FName("FillByContains_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByContainsReportsMembershipUObjectHost::StaticClass(), FName("FillByContains_2"), true));
}
/** @end */
