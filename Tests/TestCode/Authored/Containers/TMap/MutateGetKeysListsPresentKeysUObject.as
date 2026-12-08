/**
 * @version v1
 * @summary An & TMap<int, UObject> Adds one pair so GetKeys Num becomes 3.
 * @topic Containers
 *
 * MutateGetKeysListsPresentKeysUObject
 */
/**
 * @begin MutateGetKeysListsPresentKeysUObject
 * @summary An & TMap<int, UObject> Adds one pair so GetKeys Num becomes 3.
 * @topic Containers
 */
UCLASS()
class UTMapMutateGetKeysListsPresentKeysUObjectHost : UObject
{
}

void MutateGetKeysListsPresentKeysUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapMutateGetKeysListsPresentKeysUObjectHost::StaticClass(), FName("GetKeys_Mutate"), true));
}
/** @end */
