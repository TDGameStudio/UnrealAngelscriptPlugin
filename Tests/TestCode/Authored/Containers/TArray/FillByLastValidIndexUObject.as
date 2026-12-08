/**
 * @version v1
 * @summary An & TArray<UObject> is filled so Last() is the tail handle.
 * @topic Containers
 *
 * FillByLastValidIndexUObject
 */
/**
 * @begin FillByLastValidIndexUObject
 * @summary An & TArray<UObject> is filled so Last() is the tail handle.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByLastValidIndexUObjectHost : UObject
{
}

void FillByLastValidIndexUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByLastValidIndexUObjectHost::StaticClass(), FName("FillByLastValidIndex_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByLastValidIndexUObjectHost::StaticClass(), FName("FillByLastValidIndex_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByLastValidIndexUObjectHost::StaticClass(), FName("FillByLastValidIndex_2"), true));
}
/** @end */
