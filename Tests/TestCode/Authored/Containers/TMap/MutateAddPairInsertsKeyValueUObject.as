/**
 * @version v1
 * @summary An & TMap<int, UObject> receives Add of a third NewObject handle.
 * @topic Containers
 *
 * MutateAddPairInsertsKeyValueUObject
 */
/**
 * @begin MutateAddPairInsertsKeyValueUObject
 * @summary An & TMap<int, UObject> receives Add of a third NewObject handle.
 * @topic Containers
 */
UCLASS()
class UTMapMutateAddPairInsertsKeyValueUObjectHost : UObject
{
}

void MutateAddPairInsertsKeyValueUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapMutateAddPairInsertsKeyValueUObjectHost::StaticClass(), FName("AddPair_Mutate"), true));
}
/** @end */
