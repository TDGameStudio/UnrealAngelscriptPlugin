/**
 * @version v1
 * @summary An & TArray<UObject> is filled then emptied by Reset.
 * @topic Containers
 *
 * FillThenResetUObject
 */
/**
 * @begin FillThenResetUObject
 * @summary An & TArray<UObject> is filled then emptied by Reset.
 * @topic Containers
 */
UCLASS()
class UTArrayFillThenResetUObjectHost : UObject
{
}

void FillThenResetUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillThenResetUObjectHost::StaticClass(), FName("FillThenReset_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillThenResetUObjectHost::StaticClass(), FName("FillThenReset_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillThenResetUObjectHost::StaticClass(), FName("FillThenReset_2"), true));
	Result.Reset();
}
/** @end */
