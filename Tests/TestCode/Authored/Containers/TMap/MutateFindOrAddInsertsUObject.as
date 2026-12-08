/**
 * @version v1
 * @summary An & TMap<int, UObject> inserts a missing key by FindOrAdd.
 * @topic Containers
 *
 * MutateFindOrAddInsertsUObject
 */
/**
 * @begin MutateFindOrAddInsertsUObject
 * @summary An & TMap<int, UObject> inserts a missing key by FindOrAdd.
 * @topic Containers
 */
UCLASS()
class UTMapMutateFindOrAddInsertsUObjectHost : UObject
{
}

void MutateFindOrAddInsertsUObject(TMap<int, UObject>& Values)
{
	Values.FindOrAdd(30) = NewObject(GetTransientPackage(), UTMapMutateFindOrAddInsertsUObjectHost::StaticClass(), FName("FindOrAddInserts_Mutate"), true);
}
/** @end */
