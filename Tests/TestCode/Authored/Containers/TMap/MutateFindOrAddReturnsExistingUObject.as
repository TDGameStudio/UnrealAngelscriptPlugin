/**
 * @version v1
 * @summary An & TMap<int, UObject> calls FindOrAdd with a default that is ignored for an existing key.
 * @topic Containers
 *
 * MutateFindOrAddReturnsExistingUObject
 */
/**
 * @begin MutateFindOrAddReturnsExistingUObject
 * @summary An & TMap<int, UObject> calls FindOrAdd with a default that is ignored for an existing key.
 * @topic Containers
 */
UCLASS()
class UTMapMutateFindOrAddReturnsExistingUObjectHost : UObject
{
}

void MutateFindOrAddReturnsExistingUObject(TMap<int, UObject>& Values)
{
	Values.FindOrAdd(10, NewObject(GetTransientPackage(), UTMapMutateFindOrAddReturnsExistingUObjectHost::StaticClass(), FName("FindOrAddExisting_Mutate"), true));
}
/** @end */
