/**
 * @version v1
 * @summary An & TSet<UObject> receives Add of a present handle only.
 * @topic Containers
 *
 * MutateContainsMissingUObject
 */
/**
 * @begin MutateContainsMissingUObject
 * @summary An & TSet<UObject> receives Add of a present handle only.
 * @topic Containers
 */
UCLASS()
class UTSetMutateContainsMissingUObjectHost : UObject
{
}

void MutateContainsMissingUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetMutateContainsMissingUObjectHost::StaticClass(), FName("MutateContainsMissing_New"), true));
}
/** @end */
