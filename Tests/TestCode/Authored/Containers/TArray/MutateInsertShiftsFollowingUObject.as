/**
 * @version v1
 * @summary An & TArray<UObject> receives Insert of one NewObject handle.
 * @topic Containers
 *
 * MutateInsertShiftsFollowingUObject
 */
/**
 * @begin MutateInsertShiftsFollowingUObject
 * @summary An & TArray<UObject> receives Insert of one NewObject handle.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateInsertShiftsFollowingUObjectHost : UObject
{
}

void MutateInsertShiftsFollowingUObject(TArray<UObject>& Values)
{
	Values.Insert(NewObject(GetTransientPackage(), UTArrayMutateInsertShiftsFollowingUObjectHost::StaticClass(), FName("MutateInsert_Mid"), true), 1);
}
/** @end */
