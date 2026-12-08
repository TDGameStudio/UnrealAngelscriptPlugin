/**
 * @version v1
 * @summary An & TMap<int, UObject> writes an existing key through bracket access.
 * @topic Containers
 *
 * MutateIndexAccessUObject
 */
/**
 * @begin MutateIndexAccessUObject
 * @summary An & TMap<int, UObject> writes an existing key through bracket access.
 * @topic Containers
 */
UCLASS()
class UTMapMutateIndexAccessUObjectHost : UObject
{
}

void MutateIndexAccessUObject(TMap<int, UObject>& Values)
{
	Values[10] = NewObject(GetTransientPackage(), UTMapMutateIndexAccessUObjectHost::StaticClass(), FName("Index_Mutate"), true);
}
/** @end */
