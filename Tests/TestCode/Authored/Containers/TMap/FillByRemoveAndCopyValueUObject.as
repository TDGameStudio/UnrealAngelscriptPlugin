/**
 * @version v1
 * @summary An & TMap<int, UObject> is filled then RemoveAndCopyValue drops the pair.
 * @topic Containers
 *
 * FillByRemoveAndCopyValueUObject
 */
/**
 * @begin FillByRemoveAndCopyValueUObject
 * @summary An & TMap<int, UObject> is filled then RemoveAndCopyValue drops the pair.
 * @topic Containers
 */
UCLASS()
class UTMapFillByRemoveAndCopyValueUObjectHost : UObject
{
}

void FillByRemoveAndCopyValueUObject(TMap<int, UObject>& Result)
{
	UObject OutValue = nullptr;
	Result.Add(10, NewObject(GetTransientPackage(), UTMapFillByRemoveAndCopyValueUObjectHost::StaticClass(), FName("RemoveAndCopy_Fill"), true));
	Result.RemoveAndCopyValue(10, OutValue);
}
/** @end */
