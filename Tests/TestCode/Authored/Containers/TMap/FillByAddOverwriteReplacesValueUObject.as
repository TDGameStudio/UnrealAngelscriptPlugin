/**
 * @version v1
 * @summary An & TMap<int, UObject> is filled by Add then overwrite of the same key.
 * @topic Containers
 *
 * FillByAddOverwriteReplacesValueUObject
 */
/**
 * @begin FillByAddOverwriteReplacesValueUObject
 * @summary An & TMap<int, UObject> is filled by Add then overwrite of the same key.
 * @topic Containers
 */
UCLASS()
class UTMapFillByAddOverwriteReplacesValueUObjectHost : UObject
{
}

void FillByAddOverwriteReplacesValueUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapFillByAddOverwriteReplacesValueUObjectHost::StaticClass(), FName("AddOverwrite_Fill_0"), true));
	Result.Add(10, NewObject(GetTransientPackage(), UTMapFillByAddOverwriteReplacesValueUObjectHost::StaticClass(), FName("AddOverwrite_Fill_1"), true));
}
/** @end */
