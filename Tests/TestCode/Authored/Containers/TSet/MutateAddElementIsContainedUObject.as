/**
 * @version v1
 * @summary An & TSet<UObject> receives Add of a new NewObject handle.
 * @topic Containers
 *
 * MutateAddElementIsContainedUObject
 */
/**
 * @begin MutateAddElementIsContainedUObject
 * @summary An & TSet<UObject> receives Add of a new NewObject handle.
 * @topic Containers
 */
UCLASS()
class UTSetMutateAddElementIsContainedUObjectHost : UObject
{
}

void MutateAddElementIsContainedUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetMutateAddElementIsContainedUObjectHost::StaticClass(), FName("MutateAddElementIsContained_New"), true));
}
/** @end */
