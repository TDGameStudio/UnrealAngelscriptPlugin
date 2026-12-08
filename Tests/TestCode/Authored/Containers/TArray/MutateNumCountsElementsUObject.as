/**
 * @version v1
 * @summary An & TArray<UObject> Adds one NewObject so Num grows by one.
 * @topic Containers
 *
 * MutateNumCountsElementsUObject
 */
/**
 * @begin MutateNumCountsElementsUObject
 * @summary An & TArray<UObject> Adds one NewObject so Num grows by one.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateNumCountsElementsUObjectHost : UObject
{
}

void MutateNumCountsElementsUObject(TArray<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTArrayMutateNumCountsElementsUObjectHost::StaticClass(), FName("MutateNum_Tail"), true));
}
/** @end */
