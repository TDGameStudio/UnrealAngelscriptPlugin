/**
 * @version v1
 * @summary An & TArray<UObject> is filled then RemoveAt drops the first index.
 * @topic Containers
 *
 * FillByRemoveAtIndexUObject
 */
/**
 * @begin FillByRemoveAtIndexUObject
 * @summary An & TArray<UObject> is filled then RemoveAt drops the first index.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByRemoveAtIndexUObjectHost : UObject
{
}

void FillByRemoveAtIndexUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtIndexUObjectHost::StaticClass(), FName("FillByRemoveAtIndex_A"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtIndexUObjectHost::StaticClass(), FName("FillByRemoveAtIndex_B"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtIndexUObjectHost::StaticClass(), FName("FillByRemoveAtIndex_C"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtIndexUObjectHost::StaticClass(), FName("FillByRemoveAtIndex_D"), true));
	Result.RemoveAt(0);
}
/** @end */
