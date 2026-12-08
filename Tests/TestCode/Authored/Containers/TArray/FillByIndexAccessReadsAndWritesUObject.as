/**
 * @version v1
 * @summary An & TArray<UObject> is filled then [] writes one handle.
 * @topic Containers
 *
 * FillByIndexAccessReadsAndWritesUObject
 */
/**
 * @begin FillByIndexAccessReadsAndWritesUObject
 * @summary An & TArray<UObject> is filled then [] writes one handle.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByIndexAccessReadsAndWritesUObjectHost : UObject
{
}

void FillByIndexAccessReadsAndWritesUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByIndexAccessReadsAndWritesUObjectHost::StaticClass(), FName("FillByIndex_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByIndexAccessReadsAndWritesUObjectHost::StaticClass(), FName("FillByIndex_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByIndexAccessReadsAndWritesUObjectHost::StaticClass(), FName("FillByIndex_2"), true));
	Result[1] = NewObject(GetTransientPackage(), UTArrayFillByIndexAccessReadsAndWritesUObjectHost::StaticClass(), FName("FillByIndex_W"), true);
}
/** @end */
