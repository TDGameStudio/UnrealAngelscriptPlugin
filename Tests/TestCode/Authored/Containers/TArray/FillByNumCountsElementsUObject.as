/**
 * @version v1
 * @summary An & TArray<UObject> is filled so Num becomes 3.
 * @topic Containers
 *
 * FillByNumCountsElementsUObject
 */
/**
 * @begin FillByNumCountsElementsUObject
 * @summary An & TArray<UObject> is filled so Num becomes 3.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByNumCountsElementsUObjectHost : UObject
{
}

void FillByNumCountsElementsUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByNumCountsElementsUObjectHost::StaticClass(), FName("FillByNum_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByNumCountsElementsUObjectHost::StaticClass(), FName("FillByNum_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByNumCountsElementsUObjectHost::StaticClass(), FName("FillByNum_2"), true));
}
/** @end */
