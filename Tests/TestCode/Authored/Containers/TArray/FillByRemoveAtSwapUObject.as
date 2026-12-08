/**
 * @version v1
 * @summary An & TArray<UObject> is filled then RemoveAtSwap drops the first index.
 * @topic Containers
 *
 * FillByRemoveAtSwapUObject
 */
/**
 * @begin FillByRemoveAtSwapUObject
 * @summary An & TArray<UObject> is filled then RemoveAtSwap drops the first index.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByRemoveAtSwapUObjectHost : UObject
{
}

void FillByRemoveAtSwapUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtSwapUObjectHost::StaticClass(), FName("FillByRemoveAtSwap_A"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtSwapUObjectHost::StaticClass(), FName("FillByRemoveAtSwap_B"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtSwapUObjectHost::StaticClass(), FName("FillByRemoveAtSwap_C"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByRemoveAtSwapUObjectHost::StaticClass(), FName("FillByRemoveAtSwap_D"), true));
	Result.RemoveAtSwap(0);
}
/** @end */
