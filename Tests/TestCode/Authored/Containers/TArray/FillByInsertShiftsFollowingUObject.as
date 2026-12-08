/**
 * @version v1
 * @summary An & TArray<UObject> is filled by Insert of NewObject handles.
 * @topic Containers
 *
 * FillByInsertShiftsFollowingUObject
 */
/**
 * @begin FillByInsertShiftsFollowingUObject
 * @summary An & TArray<UObject> is filled by Insert of NewObject handles.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByInsertShiftsFollowingUObjectHost : UObject
{
}

void FillByInsertShiftsFollowingUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByInsertShiftsFollowingUObjectHost::StaticClass(), FName("FillByInsert_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByInsertShiftsFollowingUObjectHost::StaticClass(), FName("FillByInsert_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByInsertShiftsFollowingUObjectHost::StaticClass(), FName("FillByInsert_2"), true));
	Result.Insert(NewObject(GetTransientPackage(), UTArrayFillByInsertShiftsFollowingUObjectHost::StaticClass(), FName("FillByInsert_Mid"), true), 1);
}
/** @end */
