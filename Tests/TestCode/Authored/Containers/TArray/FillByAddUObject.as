/**
 * @version v1
 * @summary An & TArray<UObject> is filled by Add of three NewObject handles.
 * @topic Containers
 *
 * FillByAddUObject
 */
/**
 * @begin FillByAddUObject
 * @summary An & TArray<UObject> is filled by Add of three NewObject handles.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByAddUObjectHost : UObject
{
}

void FillByAddUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByAddUObjectHost::StaticClass(), FName("FillByAdd_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByAddUObjectHost::StaticClass(), FName("FillByAdd_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByAddUObjectHost::StaticClass(), FName("FillByAdd_2"), true));
}
/** @end */
