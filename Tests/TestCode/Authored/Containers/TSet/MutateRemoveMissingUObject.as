/**
 * @version v1
 * @summary An & TSet<UObject> receives Remove of an absent handle.
 * @topic Containers
 *
 * MutateRemoveMissingUObject
 */
/**
 * @begin MutateRemoveMissingUObject
 * @summary An & TSet<UObject> receives Remove of an absent handle.
 * @topic Containers
 */
UCLASS()
class UTSetMutateRemoveMissingUObjectHost : UObject
{
}

void MutateRemoveMissingUObject(TSet<UObject>& Values)
{
	Values.Remove(NewObject(GetTransientPackage(), UTSetMutateRemoveMissingUObjectHost::StaticClass(), FName("MutateRemoveMissing_Missing"), true));
}
/** @end */
