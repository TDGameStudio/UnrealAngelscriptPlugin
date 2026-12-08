/**
 * @version v1
 * @summary An & TSet<UObject> Adds one value so Num grows by one.
 * @topic Containers
 *
 * MutateNumCountsElementsUObject
 */
/**
 * @begin MutateNumCountsElementsUObject
 * @summary An & TSet<UObject> Adds one value so Num grows by one.
 * @topic Containers
 */
UCLASS()
class UTSetMutateNumCountsElementsUObjectHost : UObject
{
}

void MutateNumCountsElementsUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetMutateNumCountsElementsUObjectHost::StaticClass(), FName("MutateNumCountsElements_New"), true));
}
/** @end */
