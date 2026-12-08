/**
 * @version v1
 * @summary An & TMap<int, UObject> overwrites an existing key by Add.
 * @topic Containers
 *
 * MutateAddOverwriteReplacesValueUObject
 */
/**
 * @begin MutateAddOverwriteReplacesValueUObject
 * @summary An & TMap<int, UObject> overwrites an existing key by Add.
 * @topic Containers
 */
UCLASS()
class UTMapMutateAddOverwriteReplacesValueUObjectHost : UObject
{
}

void MutateAddOverwriteReplacesValueUObject(TMap<int, UObject>& Values)
{
	Values.Add(10, NewObject(GetTransientPackage(), UTMapMutateAddOverwriteReplacesValueUObjectHost::StaticClass(), FName("AddOverwrite_Mutate"), true));
}
/** @end */
